idf_component_register(SRCS "ble_hid.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common
                       PRIV_REQUIRES bt esp_hid esp_event)
