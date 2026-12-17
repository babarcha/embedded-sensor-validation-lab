idf_component_register(
    SRCS "bmp280.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES driver freertos
)
