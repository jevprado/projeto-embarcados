idf_component_register(SRCS "power.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common
                       PRIV_REQUIRES esp_driver_gpio esp_adc esp_hw_support)
