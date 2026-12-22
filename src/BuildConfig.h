#pragma once

// Maker Workshop sets this per profile. Other builds default to public diagnostics.
#ifndef ATC_DEVELOPER_MODE
#define ATC_DEVELOPER_MODE 0
#endif

#if ATC_DEVELOPER_MODE == 1
#define ATC_BUILD_PROFILE "atc-jc4827w543-dev"
#elif ATC_DEVELOPER_MODE == 0
#define ATC_BUILD_PROFILE "atc-jc4827w543"
#else
#error "ATC_DEVELOPER_MODE must be 0 or 1"
#endif
