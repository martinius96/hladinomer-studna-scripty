# ThingsBoard
* Integrations of Watmonitor's JSON endpoint into ThingsBoard
#
| Dir | Files | Integration | Article |
|-------|--------------|----------|----------|
| Widget | - widget.json <br> - Dashboard.json | Pull - latest data (running when visible in ThingsBoard dashboard only) | [Widget integration](https://medium.com/@your-iot/watmonitor-thingsboard-pull-integration-widget-rule-chain-372416d12775) |
| Rule_Chain_Pull | - Rule_Chain.json <br> - Dashboard.json | Pull - timeseries data (running each 5 min on background) | [Rule Chain integration](https://medium.com/@your-iot/watmonitor-thingsboard-pull-integration-widget-rule-chain-372416d12775) |
| Node-RED | - Node-RED.json | Push - timeseries data (running each 5 min in Node-RED) | [Node-RED JSON parser, MQTT Integration](https://medium.com/@your-iot/watmonitor-thingsboard-node-red-integration-6042be932edd) |
| HTTP_INTEGRATION | - uplink_converter.json | Push - timeseries data (executed on incomming HTTP request) | [HTTP integration, uplink converter](https://medium.com/@your-iot/watmonitor-thingsboard-http-integration-7f4b7c3049b9) |
| MQTT_ROUTER | - Rule_Chain_mqtt_router.json <br> - mqtt_profile_router.json | Push - MQTT router: Receive via MQTT, transform data, push to Watmonitor via HTTPS POST | [MQTT router ThingsBoard](https://medium.com/@your-iot/mqtt-router-via-thingsboard-watmonitor-5f193d6ea2ad) |
| Generator_PUSH | - periodical_data_watmonitor.json | Generate (80 - 85) & Push data to Watmonitor |  [Generator ThingsBoard]((https://medium.com/@your-iot/thingsboard-data-generator-with-http-request-e13c9b865514) |
| AI_Comparison | - watmonitor_ai.json | Compare telemetry against meta data, put result in AI response |  [AI Node ThingsBoard](https://medium.com/@your-iot/setting-up-an-ai-request-node-thingsboard-gemini-llm-ceed5d85b63) |
<img width="1338" height="154" alt="image" src="https://github.com/user-attachments/assets/d5e56ea8-e302-4bac-8a35-565505f9e06c" />
<img width="1144" height="344" alt="image" src="https://github.com/user-attachments/assets/ebf2df37-5703-4181-9426-4ec17351bc4c" />
<img width="1317" height="403" alt="image" src="https://github.com/user-attachments/assets/bc4f7fdf-70bb-407d-8680-7dfe6aa3d360" />
<img width="1610" height="322" alt="image" src="https://github.com/user-attachments/assets/2e63f645-b70d-4026-a8e0-f3e3b52766f7" />
<img width="921" height="353" alt="image" src="https://github.com/user-attachments/assets/c6a9b797-00c1-45a8-a84f-7a4c73c9a676" />

