#pragma once

// Maker Workshop sets this per profile. Other builds default to public diagnostics.
#ifndef ATC_DEVELOPER_MODE
#define ATC_DEVELOPER_MODE 0
#endif

#ifndef ATC_RESISTIVE
#define ATC_RESISTIVE 0
#endif

#if ATC_RESISTIVE != 0 && ATC_RESISTIVE != 1
#error "ATC_RESISTIVE must be 0 or 1"
#elif ATC_DEVELOPER_MODE == 1 && ATC_RESISTIVE
#error "The benchmark profile is for the capacitive board"
#elif ATC_DEVELOPER_MODE == 1
#define ATC_BUILD_PROFILE "atc-jc4827w543-dev"
#elif ATC_DEVELOPER_MODE == 0 && ATC_RESISTIVE
#define ATC_BUILD_PROFILE "atc-jc4827w543-resistive"
#elif ATC_DEVELOPER_MODE == 0
#define ATC_BUILD_PROFILE "atc-jc4827w543"
#else
#error "ATC_DEVELOPER_MODE must be 0 or 1"
#endif
