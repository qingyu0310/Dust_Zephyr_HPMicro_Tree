# Copyright (c) 2025 HPMicro
# SPDX-License-Identifier: Apache-2.0

zephyr_include_directories(. ${ZEPHYR_SDK_GLUE_MODULE_DIR}/soc/hpmicro)
zephyr_sources(
  start.S
  soc.c
)

if(CONFIG_DCACHE OR CONFIG_NOCACHE_MEMORY)
  if(DEFINED ENV{HPM_SDK_BASE})
    zephyr_sources($ENV{HPM_SDK_BASE}/drivers/src/hpm_pmp_drv.c)
  else()
    zephyr_sources(${CMAKE_CURRENT_SOURCE_DIR}/../../../../sdk_env/hpm_sdk/drivers/src/hpm_pmp_drv.c)
  endif()
endif()

if(CONFIG_SOC_ANDES_V5_HWDSP)
  zephyr_cc_option(-mext-dsp)
endif()

if(CONFIG_SOC_SERIES_HPM5E00)
  set(SOC_LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld CACHE INTERNAL "")
endif()
