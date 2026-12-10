idf_component_register(SRCS "profiles.c" "profile_table.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common
                       PRIV_REQUIRES nvs_flash)
