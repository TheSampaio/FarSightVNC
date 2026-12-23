// Copyright (C) 2011,2012 GlavSoft LLC.
// All rights reserved.
//
//-------------------------------------------------------------------------
// This file is part of the TightVNC software.  Please visit our Web site:
//
//                       http://www.tightvnc.com/
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//-------------------------------------------------------------------------
//
// Modified for FarSightVNC on 2026-11-11: without a host the viewer starts on the Home page instead of the login dialog.
// Modified for FarSightVNC on 2026-11-11: command line connections start from the options of new connections.
// Modified for FarSightVNC on 2026-11-12: the stored theme is applied before any window exists.
//

#include "client-config/ViewerConfig.h"
#include "gui/d2d/Theme.h"
#include "log-writer/LogWriter.h"
#include "TvnViewer.h"
#include "ConnectionData.h"
#include "ConnectionListener.h"
#include "ViewerCmdLine.h"
#include "DefaultConnectionConfig.h"
#include "util/ResourceLoader.h"
#include "UpdateController.h"
#include "shell/Language.h"

int APIENTRY _tWinMain(HINSTANCE hInstance, HINSTANCE,
                       LPTSTR lpCmdLine, int nCmdShow)
{
  ViewerSettingsManager::initInstance(RegistryPaths::VIEWER_PATH);
  SettingsManager *sm = ViewerSettingsManager::getInstance();

  ViewerConfig config(RegistryPaths::VIEWER_PATH);
  config.loadFromStorage(sm);
  // Before any window exists, so none of them is created light and repainted.
  Theme::setMode(config.getTheme());
  // The language of the interface (FarSightVNC's own key), before any window too.
  UiLanguage::applyStored();

  // A connection from the command line starts from the options of new
  // connections (Settings); the command line options apply over them.
  ConnectionConfig conConf;
  DefaultConnectionConfig::load(&conConf);
  ConnectionData condata;
  bool isListening = false;
  ViewerCmdLine cmd(&condata, &conConf, &config, &isListening);
  // resource-loader initialization
  ResourceLoader resourceLoader(hInstance);
  try {
    config.initLog(LogNames::LOG_DIR_NAME, LogNames::VIEWER_LOG_FILE_STUB_NAME);
  }  catch (...) {
  }

  try {
    cmd.parse();
  }
  catch (const CommandLineFormatException &exception) {
    StringStorage strError(exception.getMessage());
    MessageBox(0,
      strError.getString(),
      ProductNames::VIEWER_PRODUCT_NAME,
      MB_OK | MB_ICONERROR);
    return 0;
  }
  catch (const CommandLineFormatHelp &) {
    cmd.onHelp();
    return 0;
  } 

  LogWriter logWriter(config.getLogger());


  logWriter.debug(_T("main()"));
  logWriter.debug(_T("loading settings from storage completed"));
  logWriter.debug(_T("Log initialization completed"));
  
  int result = 0;
  try {
    TvnViewer tvnViewer(hInstance,
                        ApplicationNames::WINDOW_CLASS_NAME,
                        WindowNames::TVN_WINDOW_CLASS_NAME);
    if (isListening) {
      // FIXME: set listening connection options.
      tvnViewer.startListening(ConnectionListener::DEFAULT_PORT);
    } else if (!condata.isEmpty()) {
      tvnViewer.newConnection(&condata, &conConf);
    } else {
      // The start screen: a shell window on the Home page.
      tvnViewer.showHome();
    }
    result = tvnViewer.run();
  } catch (const Exception &ex) {
    MessageBox(0,
               StringTable::getString(IDS_UNKNOWN_ERROR_IN_VIEWER),
               ProductNames::VIEWER_PRODUCT_NAME,
               MB_OK | MB_ICONERROR);
    logWriter.debug(ex.getMessage());
  }

  // TvnViewer is destroyed here: hand over to fsvncupdater if an update is
  // staged (or an interrupted one must be repaired). Never blocks.
  launchPendingUpdaterAtExit();

  return result;
}
