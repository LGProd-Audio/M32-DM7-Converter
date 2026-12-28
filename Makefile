CXX = clang++
CXXFLAGS = -std=c++17 -O3 -Wall -mmacosx-version-min=11.0 -arch arm64 -arch x86_64
FRAMEWORKS = -lz -framework Cocoa -framework UniformTypeIdentifiers
APP = M32DM7Converter.app

all:
	mkdir -p $(APP)/Contents/MacOS $(APP)/Contents/Resources
	$(CXX) $(CXXFLAGS) $(FRAMEWORKS) m32_dm7_gui.mm -o $(APP)/Contents/MacOS/M32DM7Converter
	chmod +x $(APP)/Contents/MacOS/M32DM7Converter
	codesign --force --deep --sign - $(APP)

clean:
	rm -rf $(APP)/Contents/MacOS/M32DM7Converter
