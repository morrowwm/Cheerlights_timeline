# ESP8266 NeoPixel Strip
This sketch subscribes to the Cheerlights MQTT broker. When it receives a publication, it pushes previous colours down a string of LEDs, and sets the current colour on the first LED. There's a bit of animation to that. Colours dim depending on their age.
