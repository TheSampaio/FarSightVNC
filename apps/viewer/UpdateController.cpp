// Copyright (C) 2026 FarSightVNC contributors.
// Licensed under the GNU GPL, version 2 or (at your option) any later version.

// Standard and updater-lib headers first (see UpdateDialog.cpp).
#include "updater/FsUtil.h"
#include "updater/Installer.h"
#include "updater/UpdateService.h"

#include "UpdateController.h"
#include "UpdateDialog.h"
#include "TvnViewer.h"

#include <atomic>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace fsv::update;

namespace {

const size_t MAX_NOTES_BYTES = 64 * 1024;
const DWORD PROGRESS_POST_INTERVAL_MS = 100;

// Set by "Restart and Install Now"; read by launchPendingUpdaterAtExit().
std::atomic<bool> g_relaunchAfterExit{false};

std::wstring widen(const char *text)
{
  return utf8ToWide(text);
}

std::wstring versionText(const Version &version)
{
  return widen(version.toString().c_str());
}

// Release notes are Markdown (UTF-8); the dialog parses and renders them.
// Capped here so that the dialog never holds more than MAX_NOTES_BYTES.
const char kTruncatedMark[] = "\n\n[...]";

std::string cappedNotes(const std::string &notes)
{
  if (notes.size() <= MAX_NOTES_BYTES) {
    return notes;
  }
  // Room for the mark, so that the Markdown parser (same 64 KiB limit) keeps it.
  size_t cut = MAX_NOTES_BYTES - sizeof(kTruncatedMark);
  while (cut > 0 && (static_cast<unsigned char>(notes[cut]) & 0xC0) == 0x80) {
    --cut; // do not split a UTF-8 sequence
  }
  return notes.substr(0, cut) + kTruncatedMark;
}

std::wstring releaseDate(const std::string &publishedAt)
{
  if (publishedAt.size() >= 10 && publishedAt[4] == '-' && publishedAt[7] == '-') {
    return utf8ToWide(publishedAt.substr(0, 10));
  }
  return std::wstring();
}

std::wstring networkReason(HttpError error)
{
  switch (error) {
  case HttpError::Offline:
    return L"FarSightVNC could not reach GitHub. Check your internet connection and try again.";
  case HttpError::Timeout:
    return L"The connection to GitHub timed out. Try again later.";
  case HttpError::Tls:
    return L"A secure connection to GitHub could not be established (certificate or TLS error).";
  default:
    return L"GitHub could not be contacted. Try again later.";
  }
}

std::wstring rateLimitReason(std::uint64_t retryAfterUnix)
{
  if (retryAfterUnix == 0) {
    return L"GitHub's request limit was reached; try again later.";
  }
  std::time_t when = static_cast<std::time_t>(retryAfterUnix);
  std::tm local = {};
  if (localtime_s(&local, &when) != 0) {
    return L"GitHub's request limit was reached; try again later.";
  }
  wchar_t text[96];
  swprintf_s(text, L"GitHub's request limit was reached; try again after %02d:%02d.",
             local.tm_hour, local.tm_min);
  return text;
}

std::wstring checkFailureText(const CheckResult &result)
{
  if (result.kind == CheckResult::Kind::RateLimited ||
      result.httpError == HttpError::RateLimited) {
    return rateLimitReason(result.retryAfterUnix);
  }
  return networkReason(result.httpError) + L"\r\n\r\nYou can also open the releases page.";
}

std::wstring stageFailureText(const StageResult &result)
{
  const wchar_t *hint = L"\r\n\r\nYou can download it from the releases page instead.";
  std::wstring reason;
  switch (result.error) {
  case StageError::MissingAssets:
  case StageError::BadAssetUrl:
    reason = L"This release cannot be installed automatically.";
    break;
  case StageError::Network:
    reason = L"The update could not be downloaded. " + networkReason(result.httpError);
    break;
  case StageError::BadSignature:
  case StageError::IntegrityFailed:
    reason = L"The downloaded update failed verification and was discarded.";
    break;
  case StageError::Malformed:
  case StageError::VersionMismatch:
  case StageError::NotNewer:
  case StageError::ExtractFailed:
    reason = L"The downloaded update is not valid and was discarded.";
    break;
  case StageError::TooLarge:
    reason = L"The update is larger than expected and was not downloaded.";
    break;
  case StageError::NoSpace:
    reason = L"There is not enough free disk space to prepare the update.";
    break;
  default:
    reason = L"The update could not be saved on this computer.";
    break;
  }
  return reason + hint;
}

// Quotes one command-line argument; false if it cannot be quoted safely.
bool quoteArgument(const std::wstring &value, std::wstring &out)
{
  if (value.empty() || value.find(L'"') != std::wstring::npos) {
    return false;
  }
  out = L"\"" + value;
  if (value.back() == L'\\') {
    out += L'\\'; // keep the closing quote from being escaped
  }
  out += L"\"";
  return true;
}

std::uint64_t unixNow()
{
  return static_cast<std::uint64_t>(std::time(nullptr));
}

// "YYYY-MM-DD HH:MM" in local time, for the log.
std::wstring localTimeText(std::uint64_t unixTime)
{
  std::time_t when = static_cast<std::time_t>(unixTime);
  std::tm local = {};
  if (localtime_s(&local, &when) != 0) {
    return std::to_wstring(unixTime);
  }
  wchar_t text[32];
  swprintf_s(text, L"%04d-%02d-%02d %02d:%02d", local.tm_year + 1900, local.tm_mon + 1,
             local.tm_mday, local.tm_hour, local.tm_min);
  return text;
}

} // namespace

struct UpdateController::Impl : public UpdateDialog::Host
{
  enum class Operation { None, Check, Stage };

  Impl(HWND mainWindow, UpdateController::Host *appHost)
  : window(mainWindow), host(appHost), dialog(this) {}

  ~Impl()
  {
    cancelWork();
    if (worker.joinable()) {
      worker.join();
    }
    dialog.close();
  }

  // ------------------------------------------------------- identity (lazy)

  void ensureInitialized()
  {
    if (initialized) {
      return;
    }
    initialized = true;
    std::wstring exe = currentModulePath();
    std::optional<Version> version = readExecutableVersion(exe);
    const char *arch = buildArchitecture();
    if (!version || arch == nullptr || arch[0] == '\0') {
      return;
    }
    current = *version;
    target = detectInstallTarget(exe, arch);
    stateDir = updateStateDirectory(target.root);
    userAgent = L"FarSightVNC-Updater/" + versionText(current);
    settings = store.load();
    available = true;
  }

  // ----------------------------------------------------------- UI helpers

  void log(const std::wstring &line)
  {
    if (host != 0) {
      host->updateLog(line);
    }
  }

  std::vector<UpdateController::Host::Shell> shells()
  {
    if (host == 0) {
      return std::vector<UpdateController::Host::Shell>();
    }
    return host->updateShells();
  }

  bool fullscreenSessionShown()
  {
    std::vector<UpdateController::Host::Shell> list = shells();
    for (size_t i = 0; i < list.size(); i++) {
      if (list[i].fullscreen) {
        return true;
      }
    }
    return false;
  }

  // The foreground shell window if it belongs to this process, else the first
  // visible shell, else none (only the tray icon is left).
  HWND dialogOwner()
  {
    std::vector<UpdateController::Host::Shell> list = shells();
    HWND foreground = GetForegroundWindow();
    for (size_t i = 0; i < list.size(); i++) {
      if (list[i].window == foreground) {
        return foreground;
      }
    }
    return list.empty() ? 0 : list.front().window;
  }

  void stopDeferral()
  {
    if (deferred) {
      deferred.reset();
      KillTimer(window, TvnViewer::TIMER_UPDATE_DEFERRED);
    }
  }

  // An unfocused result (automatic check, a download finishing after the
  // dialog was closed) never appears over a full screen session: it waits
  // until no shell is in full screen (onDeferredTimer()).
  void presentDialog(UpdateDialog::State state, const std::wstring &text,
                     UpdateDialog::Focus focus)
  {
    dialog.setOptions(settings.autoCheck, effectiveIncludePrereleases(settings, current));
    bool unfocused = focus == UpdateDialog::Focus::NoActivate ||
                     (focus == UpdateDialog::Focus::Keep && !dialog.isCreated());
    if (unfocused && fullscreenSessionShown()) {
      if (!deferred) {
        log(L"Update: the notification waits until full screen ends");
      }
      deferred = std::make_pair(state, text);
      SetTimer(window, TvnViewer::TIMER_UPDATE_DEFERRED, TvnViewer::TIMER_UPDATE_DEFERRED_DELAY,
               (TIMERPROC)NULL);
      return;
    }
    stopDeferral();
    dialog.setOwner(dialogOwner());
    dialog.present(state, text, focus);
  }

  std::wstring readyText() const
  {
    std::wstring text = L"FarSightVNC " + versionText(*stagedVersion) +
      L" has been downloaded and verified. Restart FarSightVNC now to install it, or it "
      L"will be installed when you close all FarSightVNC windows. Connections stay open "
      L"until then.";
    if (needsElevation) {
      text += L"\r\n\r\nInstalling will ask for administrator permission.";
    }
    return text;
  }

  void presentAvailable(UpdateDialog::Focus focus)
  {
    UpdateDialog::AvailableInfo info;
    info.currentVersion = versionText(current);
    info.availableVersion = versionText(release->version);
    info.releaseDate = releaseDate(release->publishedAt);
    info.channel = widen(channelName(release->version.channel));
    if (isPrereleaseRelease(*release)) {
      info.channel += L" (pre-release)";
    }
    info.notesMarkdown = cappedNotes(release->notes);
    if (release->htmlUrl.rfind(kReleasesPageUrl, 0) == 0) {
      info.releaseUrl = utf8ToWide(release->htmlUrl);
    }
    info.canInstall = release->findAsset(kManifestAssetName) != nullptr &&
                      release->findAsset(kSignatureAssetName) != nullptr;
    if (info.canInstall && needsElevation) {
      info.note = L"Installing will ask for administrator permission.";
    }
    dialog.setAvailable(info);
    presentDialog(UpdateDialog::State::Available,
                  L"A new version of FarSightVNC is available.", focus);
  }

  // --------------------------------------------------------------- worker

  void cancelWork()
  {
    cancelRequested = true;
    std::lock_guard<std::mutex> lock(mutex);
    if (http) {
      http->cancel();
    }
  }

  void joinWorker()
  {
    if (worker.joinable()) {
      worker.join();
    }
    busy = false;
    operation = Operation::None;
  }

  std::shared_ptr<IHttpClient> openClient()
  {
    std::unique_ptr<IHttpClient> client = createWinHttpClient(userAgent);
    if (!client) {
      return nullptr;
    }
    std::shared_ptr<IHttpClient> shared(std::move(client));
    std::lock_guard<std::mutex> lock(mutex);
    http = shared;
    return shared;
  }

  void closeClient()
  {
    std::lock_guard<std::mutex> lock(mutex);
    http.reset();
  }

  bool startThread(Operation op, std::function<void()> body)
  {
    try {
      busy = true;
      operation = op;
      cancelRequested = false;
      worker = std::thread(std::move(body));
      return true;
    } catch (...) {
      busy = false;
      operation = Operation::None;
      return false;
    }
  }

  // The settings are re-read and saved by runCheck() on the worker thread;
  // automatic checks take the cross-process lock there (same thread).
  void startCheck(bool manual)
  {
    Version running = current;
    bool started = startThread(Operation::Check, [this, running, manual]() {
      CheckRun run;
      std::shared_ptr<IHttpClient> client = openClient();
      if (!client || cancelRequested) {
        run.status = CheckRun::Status::Checked;
        run.result.kind = CheckResult::Kind::Failed;
        run.result.httpError = client ? HttpError::Cancelled : HttpError::Other;
        run.result.detail = client ? "cancelled" : "HTTP unavailable";
        run.settings = store.load();
      } else {
        NamedMutexCheckLock checkLock;
        run = runCheck(manual ? CheckTrigger::Manual : CheckTrigger::Automatic, *client, store,
                       checkLock, running, unixNow);
      }
      closeClient();
      {
        std::lock_guard<std::mutex> lock(mutex);
        checkRun = std::move(run);
        checkManual = manual;
      }
      PostMessage(window, TvnViewer::WM_USER_UPDATE_CHECK_DONE, 0, 0);
    });
    if (!started && manual) {
      presentDialog(UpdateDialog::State::Failed,
                    L"The update check could not be started.\r\n\r\n"
                    L"You can also open the releases page.",
                    UpdateDialog::Focus::Activate);
    }
  }

  void startStage()
  {
    ReleaseInfo target_release = *release;
    Version running = current;
    std::wstring state = stateDir;

    progressReceived = 0;
    progressTotal = 0;
    lastProgressPost = GetTickCount() - PROGRESS_POST_INTERVAL_MS;

    bool started = startThread(Operation::Stage, [this, target_release, running, state]() {
      StageResult result;
      std::shared_ptr<IHttpClient> client = openClient();
      if (!client) {
        result.error = StageError::Network;
        result.httpError = HttpError::Other;
        result.detail = "HTTP unavailable";
      } else if (cancelRequested) {
        result.error = StageError::Cancelled;
      } else {
        ProgressFn progress = [this](std::uint64_t received, std::uint64_t total) {
          progressReceived = received;
          progressTotal = total;
          DWORD now = GetTickCount();
          if (now - lastProgressPost >= PROGRESS_POST_INTERVAL_MS) {
            lastProgressPost = now;
            PostMessage(window, TvnViewer::WM_USER_UPDATE_PROGRESS, 0, 0);
          }
          return !cancelRequested.load();
        };
        result = stageUpdate(*client, target_release, running, productionKeys(), state, progress);
      }
      closeClient();
      {
        std::lock_guard<std::mutex> lock(mutex);
        stageResult = std::move(result);
      }
      PostMessage(window, TvnViewer::WM_USER_UPDATE_STAGE_DONE, 0, 0);
    });
    if (!started) {
      presentDialog(UpdateDialog::State::StageFailed,
                    L"The download could not be started.\r\n\r\n"
                    L"You can download it from the releases page instead.",
                    UpdateDialog::Focus::Keep);
    }
  }

  // ------------------------------------------------- UpdateDialog::Host

  void onUpdateDownloadRequested()
  {
    if (busy || !release || !available) {
      return;
    }
    needsElevation = !canWriteDirectory(target.root);
    dialog.setProgress(0, 0);
    presentDialog(UpdateDialog::State::Downloading,
                  L"Downloading FarSightVNC " + versionText(release->version) + L"...",
                  UpdateDialog::Focus::Keep);
    startStage();
  }

  void onUpdateCancelDownload()
  {
    if (busy && operation == Operation::Stage) {
      cancelWork();
    }
  }

  void onUpdateCancelStaged()
  {
    if (!available) {
      return;
    }
    removeTree(joinPath(stateDir, kPendingDirName), stateDir);
    stagedVersion.reset();
  }

  void onUpdateRestartRequested()
  {
    if (!stagedVersion || host == 0) {
      return;
    }
    int sessions = host->updateOpenSessions();
    if (sessions > 0) {
      std::wstring question = sessions == 1
        ? std::wstring(L"1 connection is open. FarSightVNC will close it, install version ")
        : std::to_wstring(sessions) +
          L" connections are open. FarSightVNC will close them, install version ";
      question += versionText(*stagedVersion) + L" and start again.\r\n\r\nRestart now?";
      HWND parent = dialog.isCreated() ? dialog.getControl()->getWindow() : 0;
      if (MessageBoxW(parent, question.c_str(), L"FarSightVNC Update",
                      MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
      }
    }
    log(L"Update: restart and install " + versionText(*stagedVersion) + L" requested (" +
        std::to_wstring(sessions) + L" open sessions)");
    g_relaunchAfterExit = true;
    dialog.close();
    host->updateCloseAllWindows();
  }

  void onUpdateRetryRequested()
  {
    if (busy || !available) {
      return;
    }
    // A failed download is tried again; anything else checks again.
    if (dialog.state() == UpdateDialog::State::StageFailed && release) {
      onUpdateDownloadRequested();
      return;
    }
    settings = store.load();
    presentDialog(UpdateDialog::State::Checking, L"Checking for updates...",
                  UpdateDialog::Focus::Keep);
    startCheck(true);
  }

  // Each change reloads the stored settings first and saves only its own
  // value, so a schedule saved meanwhile (worker thread, other process) is kept.
  void onUpdateSkipRequested()
  {
    if (!release) {
      return;
    }
    settings = store.load();
    settings.skipped = release->version;
    store.save(settings);
  }

  void onUpdateAutoCheckToggled(bool enabled)
  {
    settings = store.load();
    settings.autoCheck = enabled;
    store.save(settings);
  }

  void onUpdatePrereleaseToggled(bool enabled)
  {
    settings = store.load();
    settings.includePrereleases = enabled;
    store.save(settings);
  }

  // ---------------------------------------------------------------- state

  HWND window;
  UpdateController::Host *host;
  UpdateDialog dialog;

  bool initialized = false;
  bool available = false;       // false: the running build cannot be updated
  Version current;
  InstallTarget target;
  std::wstring stateDir;
  std::wstring userAgent;

  UpdateSettingsStore store;
  UpdateSettings settings;

  std::thread worker;
  std::atomic<bool> busy{false};
  std::atomic<bool> cancelRequested{false};
  Operation operation = Operation::None;

  std::mutex mutex;             // guards http, checkRun, checkManual, stageResult
  std::shared_ptr<IHttpClient> http;
  CheckRun checkRun;
  bool checkManual = false;
  StageResult stageResult;

  std::atomic<std::uint64_t> progressReceived{0};
  std::atomic<std::uint64_t> progressTotal{0};
  std::atomic<DWORD> lastProgressPost{0};

  std::optional<ReleaseInfo> release;     // the release offered in the dialog
  std::optional<Version> stagedVersion;   // downloaded and verified in this session
  bool needsElevation = false;

  // An automatic offer is not repeated by this process before this time; the
  // stored schedule re-offers it on the next launch ("Remind Me Later").
  std::uint64_t quietUntil = 0;
  // An unfocused result that waits for full screen to end.
  std::optional<std::pair<UpdateDialog::State, std::wstring> > deferred;
  // The "updated to vX" notice of the last install was looked for.
  bool installResultChecked = false;
};

UpdateController::UpdateController(HWND mainWindow, Host *host)
: m_impl(new Impl(mainWindow, host))
{
}

UpdateController::~UpdateController()
{
}

bool UpdateController::interruptedUpdateFound()
{
  m_impl->ensureInitialized();
  return m_impl->available && hasPendingJournal(m_impl->target.root);
}

UpdateController::Preferences UpdateController::preferences()
{
  Impl &d = *m_impl;
  d.ensureInitialized();
  d.settings = d.store.load();
  Preferences result;
  result.available = d.available;
  result.disabledByPolicy = updatesDisabledByPolicy();
  result.autoCheck = d.settings.autoCheck;
  result.includePrereleases = d.available ? effectiveIncludePrereleases(d.settings, d.current)
                                          : d.settings.includePrereleases.value_or(false);
  result.lastCheckUnix = d.settings.lastCheckUnix;
  result.currentVersion = d.available ? versionText(d.current) : std::wstring();
  return result;
}

void UpdateController::setAutoCheck(bool enabled)
{
  Impl &d = *m_impl;
  d.ensureInitialized();
  d.settings = d.store.load();
  d.onUpdateAutoCheckToggled(enabled);
}

void UpdateController::setIncludePrereleases(bool enabled)
{
  Impl &d = *m_impl;
  d.ensureInitialized();
  d.settings = d.store.load();
  d.onUpdatePrereleaseToggled(enabled);
}

void UpdateController::onAutoCheckTimer()
{
  Impl &d = *m_impl;
  d.ensureInitialized();
  if (d.available && !d.installResultChecked) {
    // First tick: confirm an update that fsvncupdater installed while the
    // viewer was closed (once; the result file is then acknowledged).
    d.installResultChecked = true;
    if (acknowledgeInstalledUpdate(d.stateDir, d.current)) {
      d.log(L"Update: FarSightVNC was updated to " + versionText(d.current));
      d.presentDialog(UpdateDialog::State::Updated,
                      L"FarSightVNC was updated to " + versionText(d.current) + L".",
                      UpdateDialog::Focus::NoActivate);
    }
  }
  if (!d.available || d.busy || d.stagedVersion || updatesDisabledByPolicy()) {
    return;
  }
  d.settings = d.store.load();
  if (!d.settings.autoCheck) {
    return;
  }
  std::uint64_t now = unixNow();
  if (now < d.quietUntil) {
    return;
  }
  // Not due, but a release found earlier is pending: runCheck() offers it
  // again from the cache (no request).
  if (!isAutomaticCheckDue(d.settings, now) && d.settings.pendingRelease.empty()) {
    d.log(L"Update: automatic check skipped, not due until " +
          localTimeText(d.settings.nextCheckNotBeforeUnix));
    return;
  }
  d.startCheck(false);
}

void UpdateController::onShellDestroying(HWND shell)
{
  Impl &d = *m_impl;
  if (!d.dialog.isCreated()) {
    return;
  }
  HWND window = d.dialog.getControl()->getWindow();
  if (GetWindow(window, GW_OWNER) != shell) {
    return;
  }
  HWND replacement = 0;
  std::vector<UpdateController::Host::Shell> list = d.shells();
  for (size_t i = 0; i < list.size(); i++) {
    if (list[i].window != shell) {
      replacement = list[i].window;
      break;
    }
  }
  d.dialog.setOwner(replacement);
  SetWindowLongPtr(window, GWLP_HWNDPARENT, (LONG_PTR)replacement);
}

void UpdateController::onDeferredTimer()
{
  Impl &d = *m_impl;
  if (!d.deferred) {
    KillTimer(d.window, TvnViewer::TIMER_UPDATE_DEFERRED);
    return;
  }
  if (d.fullscreenSessionShown()) {
    return;
  }
  std::pair<UpdateDialog::State, std::wstring> waiting = *d.deferred;
  d.stopDeferral();
  d.presentDialog(waiting.first, waiting.second, UpdateDialog::Focus::NoActivate);
}

#ifdef _DEBUG
namespace {

// Debug builds only: FARSIGHTVNC_UPDATE_PREVIEW=<state> makes Check for
// Updates show that state of the update window with sample data, without
// any request, so its layout can be looked at (checking, uptodate, failed,
// disabled, available, downloading, verifying, ready, stagefailed, updated).
bool showPreview(UpdateDialog &dialog, HWND owner)
{
  wchar_t name[32] = L"";
  if (GetEnvironmentVariableW(L"FARSIGHTVNC_UPDATE_PREVIEW", name, 32) == 0) {
    return false;
  }
  std::wstring state(name);
  UpdateDialog::AvailableInfo info;
  info.currentVersion = L"1.9.0";
  info.availableVersion = L"1.10.0";
  info.releaseDate = L"2026-12-23";
  info.channel = L"stable";
  info.notesMarkdown =
    "## What changed\n\n- A larger Home page.\n- Search by nickname from Home.\n"
    "- The interface in Brazilian Portuguese.\n- A new update window.\n\n"
    "## Not verified\n\n- Windows 10 1607.\n";
  info.releaseUrl = L"https://github.com/TheSampaio/FarSightVNC/releases/tag/v1.10.0";
  dialog.setOptions(true, false);
  dialog.setOwner(owner);
  dialog.setAvailable(info);
  using S = UpdateDialog::State;
  using F = UpdateDialog::Focus;
  if (state == L"checking") {
    dialog.present(S::Checking, L"", F::Activate);
  } else if (state == L"uptodate") {
    dialog.present(S::UpToDate, L"FarSightVNC 1.9.0 is the latest version for the stable channel.", F::Activate);
  } else if (state == L"failed") {
    dialog.present(S::Failed, L"FarSightVNC could not reach GitHub. Check your internet connection and try again.", F::Activate);
  } else if (state == L"disabled") {
    dialog.present(S::Disabled, L"Update checks are disabled by your administrator.", F::Activate);
  } else if (state == L"downloading" || state == L"verifying") {
    dialog.present(S::Downloading, L"", F::Activate);
    std::uint64_t total = 10 * 1024 * 1024 + 512 * 1024;
    dialog.setProgress(state == L"verifying" ? total : total * 2 / 5, total);
  } else if (state == L"ready") {
    dialog.present(S::Ready, L"FarSightVNC 1.10.0 has been downloaded and verified.", F::Activate);
  } else if (state == L"stagefailed") {
    dialog.present(S::StageFailed, L"The downloaded update failed verification and was discarded.", F::Activate);
  } else if (state == L"updated") {
    dialog.present(S::Updated, L"FarSightVNC was updated to 1.10.0.", F::Activate);
  } else {
    dialog.present(S::Available, L"", F::Activate);
  }
  return true;
}

}
#endif

void UpdateController::requestManualCheck()
{
  Impl &d = *m_impl;
  d.ensureInitialized();
#ifdef _DEBUG
  if (showPreview(d.dialog, d.dialogOwner())) {
    return;
  }
#endif
  if (!d.available) {
    MessageBoxW(0, L"Update checks are not available in this build of FarSightVNC.",
                L"FarSightVNC", MB_OK | MB_ICONINFORMATION);
    return;
  }
  if (updatesDisabledByPolicy()) {
    d.presentDialog(UpdateDialog::State::Disabled,
                    L"Update checks are disabled by your administrator.",
                    UpdateDialog::Focus::Activate);
    return;
  }
  if (d.busy) {
    // An operation is running: just bring its dialog forward.
    d.dialog.reopen(UpdateDialog::Focus::Activate);
    return;
  }
  if (d.stagedVersion) {
    d.presentDialog(UpdateDialog::State::Ready, d.readyText(), UpdateDialog::Focus::Activate);
    return;
  }
  d.settings = d.store.load();
  d.presentDialog(UpdateDialog::State::Checking, L"Checking for updates...",
                  UpdateDialog::Focus::Activate);
  d.startCheck(true);
}

void UpdateController::onCheckDone()
{
  Impl &d = *m_impl;
  d.joinWorker();

  CheckRun run;
  bool manual = false;
  {
    std::lock_guard<std::mutex> lock(d.mutex);
    run = std::move(d.checkRun);
    manual = d.checkManual;
  }
  // runCheck() already saved the outcome (the schedule) on the worker thread.
  d.settings = run.settings;
  std::wstring kind = manual ? L"Update: manual check" : L"Update: automatic check";
  if (run.status == CheckRun::Status::Busy) {
    d.log(kind + L" skipped, another FarSightVNC process is checking");
    return;
  }
  if (run.status == CheckRun::Status::LockFailed) {
    d.log(kind + L" skipped: " + widen(run.result.detail.c_str()));
    return;
  }
  if (run.status == CheckRun::Status::NotDue) {
    d.log(kind + L" skipped, not due until " +
          localTimeText(run.settings.nextCheckNotBeforeUnix) + L" (checked by another process)");
    return;
  }
  CheckResult &result = run.result;
  if (result.httpError == HttpError::Cancelled) {
    d.log(kind + L" cancelled");
    return;
  }
  switch (result.kind) {
  case CheckResult::Kind::UpdateAvailable:
    d.log(kind + (run.status == CheckRun::Status::Cached
                    ? L": offering again (cached, no request) "
                    : L": found ") +
          (result.release ? versionText(result.release->version) : std::wstring(L"?")));
    break;
  case CheckResult::Kind::UpToDate:
    d.log(kind + L": up to date (" + versionText(d.current) +
          L"), next automatic check after " + localTimeText(run.settings.nextCheckNotBeforeUnix));
    break;
  case CheckResult::Kind::Failed:
  case CheckResult::Kind::RateLimited:
    d.log(kind + L" failed: " + widen(result.detail.c_str()) +
          L", next automatic check after " + localTimeText(run.settings.nextCheckNotBeforeUnix));
    break;
  }

  using Focus = UpdateDialog::Focus;
  switch (result.kind) {
  case CheckResult::Kind::UpdateAvailable:
    if (!result.release) {
      break;
    }
    d.release = std::move(result.release);
    d.needsElevation = !canWriteDirectory(d.target.root);
    if (!manual) {
      d.quietUntil = unixNow() + kCheckIntervalSeconds;
    }
    if (d.stagedVersion && *d.stagedVersion == d.release->version) {
      d.presentDialog(UpdateDialog::State::Ready, d.readyText(),
                      manual ? Focus::Activate : Focus::NoActivate);
    } else {
      d.presentAvailable(manual ? Focus::Activate : Focus::NoActivate);
    }
    break;

  case CheckResult::Kind::UpToDate:
    if (manual) {
      d.presentDialog(UpdateDialog::State::UpToDate,
                      L"FarSightVNC " + versionText(d.current) +
                      L" is the latest version for the " +
                      widen(channelName(d.current.channel)) + L" channel.",
                      Focus::Activate);
    }
    break;

  case CheckResult::Kind::Failed:
  case CheckResult::Kind::RateLimited:
    // Automatic failures are never shown.
    if (manual) {
      d.presentDialog(UpdateDialog::State::Failed, checkFailureText(result), Focus::Activate);
    }
    break;
  }
}

void UpdateController::onProgress()
{
  Impl &d = *m_impl;
  if (d.busy && d.operation == Impl::Operation::Stage) {
    d.dialog.setProgress(d.progressReceived, d.progressTotal);
  }
}

void UpdateController::onStageDone()
{
  Impl &d = *m_impl;
  d.joinWorker();

  StageResult result;
  {
    std::lock_guard<std::mutex> lock(d.mutex);
    result = std::move(d.stageResult);
  }

  using Focus = UpdateDialog::Focus;
  if (result.error == StageError::None && d.release) {
    d.stagedVersion = d.release->version;
    d.presentDialog(UpdateDialog::State::Ready, d.readyText(), Focus::Keep);
  } else if (result.error == StageError::Cancelled || result.httpError == HttpError::Cancelled) {
    if (d.release) {
      d.presentAvailable(Focus::Keep);
    }
  } else {
    d.presentDialog(UpdateDialog::State::StageFailed, stageFailureText(result), Focus::Keep);
  }
}

// ------------------------------------------------------------------ exit hook

void launchPendingUpdaterAtExit()
{
  try {
    if (updatesDisabledByPolicy()) {
      return;
    }
    const char *arch = buildArchitecture();
    if (arch == nullptr || arch[0] == '\0') {
      return;
    }
    std::wstring viewerPath = currentModulePath();
    InstallTarget target = detectInstallTarget(viewerPath, arch);
    std::wstring stateDir = updateStateDirectory(target.root);
    std::wstring pending = joinPath(stateDir, kPendingDirName);

    const wchar_t *mode = nullptr;
    if (hasPendingJournal(target.root)) {
      mode = L"--recover";
    } else if (fileExists(joinPath(pending, kReadyMarkerName))) {
      mode = L"--install";
    }
    if (mode == nullptr) {
      return;
    }
    bool install = (std::wstring(mode) == L"--install");

    // Run the updater from the state directory: it replaces the viewer folder.
    std::wstring binDir = joinPath(stateDir, L"bin");
    std::wstring binExe = joinPath(binDir, kUpdaterExeName);
    std::wstring source = joinPath(parentDirectory(viewerPath), kUpdaterExeName);
    if (!fileExists(source) && install) {
      // Staged files keep the manifest layout (flat): filessvncupdater.exe.
      source = joinPath(joinPath(pending, L"files"), kUpdaterExeName);
    }
    if (!ensureDirectory(binDir)) {
      return;
    }
    if (fileExists(source)) {
      if (!CopyFileW(source.c_str(), binExe.c_str(), FALSE)) {
        return;
      }
    } else if (!fileExists(binExe)) {
      return;
    }

    std::wstring qExe, qState, qViewer;
    if (!quoteArgument(binExe, qExe) || !quoteArgument(stateDir, qState) ||
        !quoteArgument(viewerPath, qViewer)) {
      return;
    }
    std::wstring commandLine = qExe + L" --protocol 1 " + mode + L" --state " + qState +
                               L" --viewer " + qViewer + L" --arch " + utf8ToWide(arch) +
                               L" --parent-pid " + std::to_wstring(GetCurrentProcessId());
    if (g_relaunchAfterExit) {
      // "Restart and Install Now": the (unelevated) updater starts the viewer
      // again after a successful install.
      commandLine += L" --relaunch";
    }
    std::vector<wchar_t> buffer(commandLine.begin(), commandLine.end());
    buffer.push_back(L'\0');

    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    DWORD flags = CREATE_BREAKAWAY_FROM_JOB | CREATE_NO_WINDOW;
    BOOL created = CreateProcessW(binExe.c_str(), buffer.data(), 0, 0, FALSE, flags, 0,
                                  binDir.c_str(), &startup, &process);
    if (!created && GetLastError() == ERROR_ACCESS_DENIED) {
      // The job does not allow breakaway: start inside it.
      flags = CREATE_NO_WINDOW;
      created = CreateProcessW(binExe.c_str(), buffer.data(), 0, 0, FALSE, flags, 0,
                               binDir.c_str(), &startup, &process);
    }
    if (created) {
      CloseHandle(process.hThread);
      CloseHandle(process.hProcess);
    }
  } catch (...) {
    // Exiting: nothing can be reported, and the update stays staged.
  }
}
