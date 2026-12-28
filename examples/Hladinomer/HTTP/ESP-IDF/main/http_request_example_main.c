/*|-----------------------------------------------------------------------------------|*/
/*|Project: Water level monitor - HTTP - HC-SR04 / JSN-SR04T / HY-SRF05               |*/
/*|ESP32 (DevKit, Generic) - ESP-IDF v5.2                                             |*/
/*|Autor: Martin Chlebovec (martinius96)                                              |*/
/*|E-mail: martinius96@gmail.com                                                      |*/
/*|Proejct info: https://martinius96.github.io/hladinomer-studna-scripty/en/          |*/
/*|Test web interface: http://arduino.clanweb.eu/studna_s_prekladom/?lang=en          |*/
/*|Revision: 5th Nov 2024                                                             |*/
/*|-----------------------------------------------------------------------------------|*/

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "protocol_examples_common.h"

#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/netdb.h"
#include "lwip/dns.h"

#include "ultrasonic.h"

/* Constants that aren't configurable in menuconfig */

#define MAX_DISTANCE_CM 450 // 5m max
#define GPIO_TRIGGER	22
#define GPIO_ECHO	23
// Webserver
#define WEB_SERVER "arduino.clanweb.eu"
#define WEB_PORT "80"


static const char *TAG = "http_request";
static const char *TAG2 = "ultrasonic_measurement";

QueueHandle_t  q=NULL;
static void ultrasonic(void *pvParamters)
{
	ultrasonic_sensor_t sensor = {
		.trigger_pin = GPIO_TRIGGER,
		.echo_pin = GPIO_ECHO
	};

	ultrasonic_init(&sensor);
  uint32_t distance = 0;
    if(q == NULL){
        printf("Queue is not ready \n");
        return;
    }
	while (true) {
  uint32_t avg_distance = 0;
  int index_loop = 1;
  while(index_loop<=10){
		esp_err_t res = ultrasonic_measure_cm(&sensor, MAX_DISTANCE_CM, &distance);
		if (res != ESP_OK) {
			printf("Error: ");
			switch (res) {
				case ESP_ERR_ULTRASONIC_PING:
					printf("Cannot ping (device is in invalid state)\n");
					break;
				case ESP_ERR_ULTRASONIC_PING_TIMEOUT:
					printf("Ping timeout (no device found)\n");
					break;
				case ESP_ERR_ULTRASONIC_ECHO_TIMEOUT:
					printf("Echo timeout (i.e. distance too big)\n");
					break;
				default:
					printf("%d\n", res);
			}
		} else {
			printf("Measurement %d: %ld cm\n", index_loop, distance);
            vTaskDelay(30 / portTICK_PERIOD_MS);
       avg_distance +=  distance;
      index_loop++;
		}
    }
      avg_distance = avg_distance / 10;
      distance  = avg_distance;
      xQueueSend(q,(void *)&distance,(TickType_t )0); // add the value to the queue
            for(int countdown = 300; countdown >= 0; countdown--) { //300s countdown before sending again
            ESP_LOGI(TAG2, "%d... ", countdown);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
	}
}

static void http_get_task(void *pvParameters)
{
    (void)pvParameters;

    const struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
    };
    struct addrinfo *res = NULL;
    char recv_buf[64];
    char values[256];
    char request[1024];
    uint32_t distance = 0;

    if (q == NULL) {
        ESP_LOGE(TAG, "Queue is not ready");
        vTaskSuspend(NULL);
    }

    while (true) {
        if (xQueueReceive(q, &distance, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        int vlen = snprintf(values, sizeof(values), "hodnota=%" PRIu32 "&token=123456789", distance);
        if (vlen < 0 || vlen >= (int)sizeof(values)) {
            ESP_LOGE(TAG, "Values buffer overflow");
            continue;
        }

        int rlen = snprintf(
            request,
            sizeof(request),
            "POST /studna_s_prekladom/data.php HTTP/1.0\r\n"
            "Host: %s\r\n"
            "User-Agent: ESP32\r\n"
            "Connection: close\r\n"
            "Content-Type: application/x-www-form-urlencoded\r\n"
            "Content-Length: %d\r\n\r\n"
            "%s",
            WEB_SERVER,
            vlen,
            values
        );
        if (rlen < 0 || rlen >= (int)sizeof(request)) {
            ESP_LOGE(TAG, "Request buffer overflow");
            continue;
        }

        int err = getaddrinfo(WEB_SERVER, WEB_PORT, &hints, &res);
        if (err != 0 || res == NULL) {
            ESP_LOGE(TAG, "DNS lookup failed err=%d res=%p", err, res);
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        char ip_str[INET_ADDRSTRLEN] = {0};
        struct sockaddr_in *addr_in = (struct sockaddr_in *)res->ai_addr;
        inet_ntop(AF_INET, &addr_in->sin_addr, ip_str, sizeof(ip_str));
        ESP_LOGI(TAG, "DNS lookup succeeded. IP=%s", ip_str);

        int s = socket(res->ai_family, res->ai_socktype, IPPROTO_TCP);
        if (s < 0) {
            ESP_LOGE(TAG, "... Failed to allocate socket. errno=%d", errno);
            freeaddrinfo(res);
            res = NULL;
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        ESP_LOGI(TAG, "... allocated socket");

        if (connect(s, res->ai_addr, res->ai_addrlen) != 0) {
            ESP_LOGE(TAG, "... socket connect failed errno=%d", errno);
            close(s);
            freeaddrinfo(res);
            res = NULL;
            vTaskDelay(pdMS_TO_TICKS(4000));
            continue;
        }
        ESP_LOGI(TAG, "... connected");

        freeaddrinfo(res);
        res = NULL;

        size_t total_sent = 0;
        size_t req_len = (size_t)rlen;
        bool send_ok = true;
        while (total_sent < req_len) {
            ssize_t sent = write(s, request + total_sent, req_len - total_sent);
            if (sent <= 0) {
                ESP_LOGE(TAG, "... socket send failed errno=%d", errno);
                send_ok = false;
                break;
            }
            total_sent += (size_t)sent;
        }
        if (!send_ok) {
            close(s);
            vTaskDelay(pdMS_TO_TICKS(4000));
            continue;
        }
        ESP_LOGI(TAG, "... socket send success");

        struct timeval receiving_timeout = {
            .tv_sec = 5,
            .tv_usec = 0,
        };
        if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &receiving_timeout, sizeof(receiving_timeout)) < 0) {
            ESP_LOGE(TAG, "... failed to set socket receiving timeout errno=%d", errno);
            close(s);
            vTaskDelay(pdMS_TO_TICKS(4000));
            continue;
        }
        ESP_LOGI(TAG, "... set socket receiving timeout success");

        int r = 0;
        while ((r = read(s, recv_buf, sizeof(recv_buf) - 1)) > 0) {
            recv_buf[r] = '\0';
            printf("%s", recv_buf);
        }
        int last_errno = errno;
        printf("\n");

        ESP_LOGI(TAG, "... done reading from socket. Last read return=%d errno=%d.", r, last_errno);
        close(s);
        ESP_LOGI(TAG, "Starting again!");
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK( nvs_flash_init() );
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* This helper function configures Wi-Fi or Ethernet, as selected in menuconfig.
     * Read "Establishing Wi-Fi or Ethernet Connection" section in
     * examples/protocols/README.md for more information about this function.
     */
    ESP_ERROR_CHECK(example_connect());
     q=xQueueCreate(20,sizeof(unsigned long));
    if(q != NULL){
        printf("Queue is created\n");
        vTaskDelay(1000/portTICK_PERIOD_MS); //wait for a second
        xTaskCreate(&ultrasonic, "ultrasonic", 2048, NULL, 5, NULL);
        printf("producer task  started\n");
        xTaskCreate(&http_get_task, "http_get_task", 4096, NULL, 5, NULL);
        printf("consumer task  started\n");
    }else{
        printf("Queue creation failed");
    }    

}
