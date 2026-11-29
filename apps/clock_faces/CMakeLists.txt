idf_component_register(SRCS "clock_faces.c" "clock_draw.c" "clock_canvas.c" "clock_type.c" "clock_custom.c"
                       PRIV_REQUIRES os esp_netif esp_timer app_manager)
