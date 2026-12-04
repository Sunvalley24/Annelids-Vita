cmake_minimum_required(VERSION 3.5)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()

project(Annelids)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Annelids")
set(VITA_TITLEID  "ANLD00001")
set(VITA_VERSION  "01.00")

add_compile_options(-Wl,-q -O3 )
add_link_options(-Wl,-q )

include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/so_util
  ${CMAKE_CURRENT_SOURCE_DIR}/FalsoJNI
)

add_executable(${PROJECT_NAME}
  main.cpp
  so_util/so_util.c
  FalsoJNI/FalsoJNI.c
  FalsoJNI/FalsoJNI_ImplBridge.c
  FalsoJNI/FalsoJNI_Logger.c
  FalsoJNI/converter.c
  FalsoJNI_Impl.c
)

target_link_libraries(${PROJECT_NAME}
  vitaGL
  vitashark
  SceShaccCg_stub
  SceShaccCgExt
  taihen_stub
  kubridge_stub
  mathneon
  SceAppMgr_stub
  z
  m
  SceDisplay_stub
  SceGxm_stub
  SceSysmodule_stub
  SceCtrl_stub
  SceTouch_stub
  SceAudio_stub
  SceAppUtil_stub
  SceCommonDialog_stub
  SceKernelDmacMgr_stub
  SceNet_stub
  SceNetCtl_stub
  SceIofilemgr_stub
  ScePower_stub
)

vita_create_self(eboot.bin ${PROJECT_NAME} UNSAFE)
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/pic0.png sce_sys/pic0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
)
