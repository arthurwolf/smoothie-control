#pragma once
inline constexpr unsigned RTC_CNTL_OPTION1_REG=1;
inline constexpr unsigned RTC_CNTL_FORCE_DOWNLOAD_BOOT=2;
void host_register_write(unsigned address,unsigned value);
#define REG_WRITE(address,value) host_register_write(address,value)
