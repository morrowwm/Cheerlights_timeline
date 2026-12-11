# 
This sketch subscribes to the Cheerlights MQTT broker. When it receives a publication, it pushes previous colours down a string of Neopixels, and sets the current colour on the first LED. There's a bit of animation to that. Colours dim depending on their age.

I currently have some donated ws2811 led strips, which are annoying because they're only controllable in sets of three. 
