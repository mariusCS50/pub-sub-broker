CXX = g++
CXXFLAGS = -Wall -Wextra -Wno-error=unused-variable

.PHONY: all clean

all: server subscriber

server: server.cpp utils.cpp
	$(CXX) $(CXXFLAGS) -o server server.cpp utils.cpp

subscriber: subscriber.cpp utils.cpp
	$(CXX) $(CXXFLAGS) -o subscriber subscriber.cpp utils.cpp

clean:
	rm -f server subscriber