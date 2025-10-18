set(plugin_name fusiontweakstyle)

set(${plugin_name}_SRCS
    FusionTweakStyle.h
    FusionTweakStyle.cpp
    plugin.cpp
)

add_library(${plugin_name} MODULE ${${plugin_name}_SRCS})

target_link_libraries(${plugin_name}
    PRIVATE
        Qt${QT_MAJOR_VERSION}::Widgets
)

set_target_properties(${plugin_name} PROPERTIES
    OUTPUT_NAME ${plugin_name}
)

install(TARGETS ${plugin_name} DESTINATION ${KDE_INSTALL_PLUGINDIR}/styles)

