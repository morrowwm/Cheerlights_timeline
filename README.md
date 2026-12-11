# 
This sketch subscribes to the Cheerlights MQTT broker, topic "cheerlights". After it receives a publication and parses the new set color, it pushes previous colours down a string of Neopixels, and sets the current colour on the first LED. There's a bit of animation to that. Colours dim depending on their age.

There is also a startup animation to count neopixels and make sure they work.

I currently have some donated ws2811 led strips, which are annoying because they're only controllable in sets of three. 
