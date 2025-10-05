idf_component_register(
    SRCS "sdcard_bsp.c"
    INCLUDE_DIRS "."
    REQUIRES driver
    PRIV_REQUIRES sdmmc fatfs
)
#REQUIRES fatfs
#PRIV_REQUIRES