# The D-Bus side without UI, shared by the program and the tests
qt_add_library(glacierportalcore STATIC
    desktopentries.cpp desktopentries.h
    dialoghost.h
    dialogrequest.cpp dialogrequest.h
    portalservice.cpp portalservice.h
    portaltypes.cpp portaltypes.h
    themesettings.cpp themesettings.h
)
target_include_directories(glacierportalcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(glacierportalcore PUBLIC
    Qt6::Core
    Qt6::DBus
    Qt6::Gui
)

qt_add_executable(xdg-desktop-portal-glacier
    iconprovider.cpp iconprovider.h
    main.cpp
    qmldialoghost.cpp qmldialoghost.h
)

qt_add_qml_module(xdg-desktop-portal-glacier
    URI Glacier.Portal
    QML_FILES
        qml/AppChooserDialog.qml
        qml/FileChooserDialog.qml
)

target_link_libraries(xdg-desktop-portal-glacier PRIVATE
    glacierportalcore
    Qt6::Qml
    Qt6::Quick
    PkgConfig::MLITE6
)

install(TARGETS xdg-desktop-portal-glacier
    RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}
)
