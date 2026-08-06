#include <Arduino.h>
#include <WiFi.h>
#include <micro_ros_platformio.h>
#include <stdio.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/bool.h>
#include <std_msgs/msg/empty.h>

// ---------------- Config à adapter ----------------
const char* ssid     = "TUNISIETELECOM-2.4G-kGz3";
const char* password = "KHhD8xP4";

IPAddress agent_ip(192, 168, 100, 17);
const int  agent_port = 8888;

#define BUTTON_PIN 0
#define LED_PIN 2
// ----------------------------------------------------

rcl_publisher_t button_pub;
rcl_subscription_t led_sub;
std_msgs__msg__Empty empty_msg;
std_msgs__msg__Bool led_msg;
rclc_executor_t executor;
rclc_support_t support;
rcl_node_t node;
rcl_allocator_t allocator;

bool last_state = HIGH;
unsigned long last_debounce = 0;
const unsigned long debounce_delay = 200;

#define RCCHECK(fn) { rcl_ret_t rc = fn; if (rc != RCL_RET_OK) { error_loop(); } }

void error_loop() {
  while (1) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(100);
  }
}

void led_callback(const void * msgin) {
  const std_msgs__msg__Bool * msg = (const std_msgs__msg__Bool *)msgin;
  digitalWrite(LED_PIN, msg->data ? HIGH : LOW);
  Serial.print("LED command received: ");
  Serial.println(msg->data ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  set_microros_wifi_transports((char*)ssid, (char*)password, agent_ip, agent_port);

  delay(2000);

  allocator = rcl_get_default_allocator();

  RCCHECK(rclc_support_init(&support, 0, NULL, &allocator));
  RCCHECK(rclc_node_init_default(&node, "esp32_led_node", "", &support));

  RCCHECK(rclc_publisher_init_default(
    &button_pub, &node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Empty),
    "/esp32/button_press"));

  RCCHECK(rclc_subscription_init_default(
    &led_sub, &node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Bool),
    "/esp32/led_cmd"));

  RCCHECK(rclc_executor_init(&executor, &support.context, 1, &allocator));
  RCCHECK(rclc_executor_add_subscription(&executor, &led_sub, &led_msg, &led_callback, ON_NEW_DATA));

  Serial.println("micro-ROS ESP32 LED node ready.");
}

void loop() {
  bool current_state = digitalRead(BUTTON_PIN);

  if (current_state == LOW && last_state == HIGH &&
      (millis() - last_debounce) > debounce_delay) {
    rcl_publish(&button_pub, &empty_msg, NULL);
    last_debounce = millis();
  }
  last_state = current_state;

  rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100));
  delay(10);
}