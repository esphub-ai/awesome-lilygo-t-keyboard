idf_component_register(SRC_DIRS "${EH_PROJECT_DIR}"
    INCLUDE_DIRS "${EH_PROJECT_DIR}"
    REQUIRES eh_agent esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_ledc
             esp_timer esp_hw_support esp_rom nvs_flash)
target_compile_options(${COMPONENT_LIB} PRIVATE -O3 -fno-math-errno)
