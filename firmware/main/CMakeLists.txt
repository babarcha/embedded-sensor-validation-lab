idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES service
    PRIV_REQUIRES freertos
)
