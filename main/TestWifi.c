#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "driver/gpio.h"
#include "esp_spiffs.h"

#define TAG "WIFI"
#define LED GPIO_NUM_18


void spiffs_init(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true,
    };
    esp_vfs_spiffs_register(&conf);
}

static esp_err_t index_get_handler(httpd_req_t *req)
{
    FILE *f = fopen("/spiffs/index.html", "r");
    if (!f) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    char buf[256];
    while (fgets(buf, sizeof(buf), f)) {
        httpd_resp_sendstr_chunk(req, buf);
    }

    fclose(f);
    httpd_resp_sendstr_chunk(req, NULL); // end chunk
    return ESP_OK;
}



static esp_err_t led_get_handler(httpd_req_t *req)
{
    char buf[256];
    char state[10];

    FILE *f = fopen("/spiffs/index.html", "r");
    if (!f) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }


    if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK) {
        if (httpd_query_key_value(buf, "state", state, sizeof(state)) == ESP_OK) {

            if (strcmp(state, "on") == 0) {
                gpio_set_level(LED, 1);
            } else if (strcmp(state, "off") == 0) {
                gpio_set_level(LED, 0);
            }
        }
    }

    while (fgets(buf, sizeof(buf), f)) {
        httpd_resp_sendstr_chunk(req, buf);
    }

    fclose(f);
    httpd_resp_sendstr_chunk(req, NULL); // end chunk
    return ESP_OK;

    // httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    // return ESP_OK;
}

static httpd_handle_t server = NULL;

void start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    if (httpd_start(&server, &config) == ESP_OK) {

        httpd_uri_t root = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = index_get_handler
        };

        httpd_uri_t led = {
            .uri = "/led",
            .method = HTTP_GET,
            .handler = led_get_handler
        };

        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &led);
    }
}

 
static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
       ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        start_webserver();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI("WIFI", "Disconnected, retry...");
        esp_wifi_connect();
    }
}

void wifi_sta_init(void){
   ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        NULL));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        NULL,
        NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "BLUZY",
            .password = "12345678@",
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void led_init(){
    gpio_config_t led = {
        .pin_bit_mask = (1ULL << LED),         /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_OUTPUT,          /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_DISABLE,       /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE,   /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE, 
    };

    gpio_config(&led);
    gpio_set_level(LED, 0);
}

void app_main(void){
    led_init();
    ESP_ERROR_CHECK(nvs_flash_init());
    spiffs_init();
    wifi_sta_init();

}