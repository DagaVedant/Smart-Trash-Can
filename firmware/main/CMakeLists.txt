idf_component_register(SRCS "main.cpp" "scale.cpp" "pan.cpp" "vision.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES sortlogic esp-dl esp32-camera esp_adc esp_driver_gpio esp_driver_ledc esp_timer nvs_flash)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)

idf_component_get_property(espdl_dir espressif__esp-dl COMPONENT_DIR)
set(cmake_dir ${espdl_dir}/fbs_loader/cmake)
include(${cmake_dir}/utilities.cmake)
target_add_aligned_binary_data(${COMPONENT_LIB} "${COMPONENT_DIR}/../../machine-learning/models/smartbin.espdl" BINARY)
