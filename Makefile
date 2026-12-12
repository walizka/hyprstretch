CXXFLAGS ?= -O2
all: hyprstretch.so

hyprstretch.so: src/main.cpp
	$(CXX) -shared -fPIC --no-gnu-unique $(CXXFLAGS) -std=c++2b src/main.cpp -o $@ `pkg-config --cflags pixman-1 libdrm hyprland pangocairo libinput libudev wayland-server xkbcommon`

clean:
	rm -f hyprstretch.so
