// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
#ifndef _UI_MOTION_H_
#define _UI_MOTION_H_

#include "util/winhdr.h"

namespace fsv::shell {

inline bool clientAnimationsEnabled()
{
  // SPI_GETCLIENTAREAANIMATION is declared only for newer SDK targets.
  constexpr UINT getClientAreaAnimation = 0x1042;
  BOOL enabled = FALSE;
  return SystemParametersInfo(getClientAreaAnimation, 0, &enabled, 0) && enabled;
}

// Ease out from the current position to the destination.
inline float easeOut(float progress)
{
  float remaining = 1.0f - progress;
  return 1.0f - remaining * remaining * remaining;
}

} // namespace fsv::shell

#endif
