pkg_get_variable(SYSTEMD_USER_UNIT_DIR systemd systemduserunitdir)
if(NOT SYSTEMD_USER_UNIT_DIR)
    set(SYSTEMD_USER_UNIT_DIR ${CMAKE_INSTALL_PREFIX}/lib/systemd/user)
endif()

set(LIBEXECDIR ${CMAKE_INSTALL_FULL_LIBEXECDIR})
configure_file(org.freedesktop.impl.portal.desktop.glacier.service.in
    org.freedesktop.impl.portal.desktop.glacier.service @ONLY)
configure_file(xdg-desktop-portal-glacier.service.in xdg-desktop-portal-glacier.service @ONLY)

install(FILES glacier.portal
    DESTINATION ${CMAKE_INSTALL_DATADIR}/xdg-desktop-portal/portals)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.freedesktop.impl.portal.desktop.glacier.service
    DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/xdg-desktop-portal-glacier.service
    DESTINATION ${SYSTEMD_USER_UNIT_DIR})
