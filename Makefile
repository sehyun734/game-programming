CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Isrc -Iinclude $(shell sdl2-config --cflags)
LDFLAGS  = $(shell sdl2-config --libs) -lSDL2_ttf -lSDL2_image
TARGET   = build/game
SRC      = src/main.cpp
HEADERS  = $(shell find src -name '*.h')

JSON_URL = https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
JSON_DST = include/nlohmann/json.hpp

all: vendor $(TARGET)

$(TARGET): $(SRC) $(HEADERS) | build
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

# 외부 헤더 라이브러리 다운로드
vendor: $(JSON_DST)

$(JSON_DST):
	mkdir -p include/nlohmann
	curl -sL $(JSON_URL) -o $@

build:
	mkdir -p build

run: all
	./$(TARGET)

clean:
	rm -rf build

# 외부 헤더 초기화
clean-include:
	rm -rf include

.PHONY: all run clean clean-include vendor
