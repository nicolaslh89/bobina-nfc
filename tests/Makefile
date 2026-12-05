# Host tests. Needs a C++17 compiler and ArduinoJson (header-only).
# ARDUINOJSON can point to a local copy of the ArduinoJson "src" folder;
# by default it is fetched next to this Makefile.
ARDUINOJSON ?= ArduinoJson/src
FW := ../firmware/bobina-nfc

test: $(ARDUINOJSON)/ArduinoJson.h
	$(CXX) -std=c++17 -Wall -Wextra -O1 -fsanitize=address,undefined \
	  -I$(ARDUINOJSON) test_main.cpp $(FW)/ndef.cpp $(FW)/spool.cpp -o run_tests
	./run_tests

ArduinoJson/src/ArduinoJson.h:
	git clone --depth 1 --branch v7.4.3 https://github.com/bblanchon/ArduinoJson.git

clean:
	rm -rf run_tests ArduinoJson

.PHONY: test clean
