# SPDX-FileCopyrightText: 2024 Chris Rizzitello <sithlord48@gmail.com>
# SPDX-License-Identifier: MIT

# HACK This is set when the files is included so its the real path
# calling CMAKE_CURRENT_LIST_DIR after include would return the wrong scope var
set(MY_DIR ${CMAKE_CURRENT_LIST_DIR})

install(CODE "execute_process(COMMAND
  ${DEPLOYQT}
  \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_PROJECT_PROPER_NAME}.app\"
  -timestamp -codesign=-
)")

# Bundle whatever macdeployqt missed and sign (see the script for why)
set(MACOS_CODESIGN_IDENTITY "-" CACHE STRING
  "codesign identity for the installed app; \"-\" is ad-hoc, which loses privacy grants on every rebuild")
set(MACOS_CODESIGN_KEYCHAIN "" CACHE FILEPATH "keychain holding MACOS_CODESIGN_IDENTITY (optional)")
set(QT_LIB_DIR "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_LIBS}")
install(CODE "execute_process(COMMAND
  \"${MY_DIR}/bundle-deps.sh\"
  \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_PROJECT_PROPER_NAME}.app\"
  \"${QT_LIB_DIR}\"
  \"${MACOS_CODESIGN_IDENTITY}\"
  \"${MACOS_CODESIGN_KEYCHAIN}\"
  COMMAND_ERROR_IS_FATAL ANY
)")

set(OS_STRING "macos-${BUILD_ARCHITECTURE}")
set(CPACK_PACKAGE_ICON "${MY_DIR}/dmg-volume.icns")
set(CPACK_DMG_BACKGROUND_IMAGE "${MY_DIR}/dmg-background.tiff")
set(CPACK_DMG_DS_STORE_SETUP_SCRIPT "${MY_DIR}/generate_ds_store.applescript")
set(CPACK_DMG_VOLUME_NAME "${CMAKE_PROJECT_PROPER_NAME}")
set(CPACK_DMG_SLA_USE_RESOURCE_FILE_LICENSE ON)
set(CPACK_GENERATOR "DragNDrop")
