idf_component_register(SRCS "ui.c" "oled.c" "feedback.c" "font5x7.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common
                       PRIV_REQUIRES profiles esp_lcd esp_driver_i2c esp_driver_ledc)
