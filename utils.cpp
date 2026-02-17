#include "utils.hpp"

using namespace std;

// Create a UDP server socket and bind it to the specified port
int create_udp_server_socket(int port) {
	int udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (udp_socket < 0) {
		perror("[SERV] Error while creating UDP socket");
		exit(EXIT_FAILURE);
	}

	struct sockaddr_in udp_addr = {};
	udp_addr.sin_family = AF_INET;
	udp_addr.sin_port = htons(port);
	udp_addr.sin_addr.s_addr = INADDR_ANY;

	if (bind(udp_socket, (struct sockaddr*)&udp_addr, sizeof(udp_addr)) < 0) {
		perror("[SERV] Couldn't bind UDP socket to port");
		exit(EXIT_FAILURE);
	}

	return udp_socket;
}

// Create a TCP server socket and bind it to the specified port
int create_tcp_server_socket(int port) {
	int tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (tcp_socket < 0) {
		perror("[SERV] Error while creating TCP socket");
		exit(EXIT_FAILURE);
	}

	const int enable = 1;
	if (setsockopt(tcp_socket, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(enable)) < 0) {
		perror("[SERV] Error while setting TCP_NODELAY");
		exit(EXIT_FAILURE);
	}

	struct sockaddr_in tcp_addr = {};
	tcp_addr.sin_family = AF_INET;
	tcp_addr.sin_port = htons(port);
	tcp_addr.sin_addr.s_addr = INADDR_ANY;

	if (bind(tcp_socket, (struct sockaddr*)&tcp_addr, sizeof(tcp_addr)) < 0) {
		perror("[SERV] Couldn't bind TCP socket to port");
		exit(EXIT_FAILURE);
	}

	if (listen(tcp_socket, MAX_CLIENTS) < 0) {
		perror("[SERV] Error while listening on TCP socket");
		exit(EXIT_FAILURE);
	}

	return tcp_socket;
}

// Create a TCP client socket and connect it to the specified server address and port
int create_tcp_client_socket(struct sockaddr_in *server_addr, int server_port, char *server_ip) {
	int tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (tcp_socket < 0) {
		perror("[CLIENT] Error while creating TCP socket");
		exit(EXIT_FAILURE);
	}

	const int enable = 1;
	if (setsockopt(tcp_socket, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(enable)) < 0) {
		perror("[CLIENT] Error while setting TCP_NODELAY");
		exit(EXIT_FAILURE);
	}

	server_addr->sin_family = AF_INET;
	server_addr->sin_port = htons(server_port);
	if (inet_pton(AF_INET, server_ip, &server_addr->sin_addr) <= 0) {
		perror("[CLIENT] Invalid address");
		exit(EXIT_FAILURE);
	}

	return tcp_socket;
}

// Send all bytes from the buffer to the socket
int send_all(int sockfd, void *buffer, int len) {
    size_t bytes_sent = 0;
    size_t bytes_remaining = len;
    char *buff = (char *)buffer;

    while (bytes_remaining > 0) {
        ssize_t rc = send(sockfd, buff + bytes_sent, bytes_remaining, 0);
        if (rc < 0) {
			if (errno == EINTR) {
                continue;
            }
			perror("[SEND] Error while sending data");
            return -1;
        } else if (rc == 0) {
			perror("[SEND] Connection closed");
           	return 0;
        }

        bytes_sent += rc;
        bytes_remaining -= rc;
    }

    return bytes_sent;
}

// Receive all bytes from the socket into the buffer
int recv_all(int sockfd, void *buffer, size_t len) {
    size_t bytes_received = 0;
    size_t bytes_remaining = len;
    char *buff = (char *)buffer;

    while (bytes_remaining > 0) {
        ssize_t rc = recv(sockfd, buff + bytes_received, bytes_remaining, 0);
        if (rc < 0) {
			if (errno == EINTR) {
                continue;
            }
			perror("[RECV] Error while receiving data");
            return -1;
        } else if (rc == 0) {
			perror("[RECV] Connection closed");
           	return 0;
        }

        bytes_received += rc;
        bytes_remaining -= rc;
    }

    return bytes_received;
}

// Send a STP request to the server
int send_stp_request(int socket_desc, uint8_t req_type, char *client_id, char *topic) {
	struct stp stp_packet = {
		.flag = STP_REQUEST,
		.req = {
			.type = req_type,
			.client_id = {0},
			.topic = {0}
		}
	};

	if (topic != NULL) {
		memcpy(stp_packet.req.topic, topic, strlen(topic));
		stp_packet.req.topic[strlen(topic)] = '\0';
	}
	memcpy(stp_packet.req.client_id, client_id, strlen(client_id));
	stp_packet.req.client_id[strlen(client_id)] = '\0';

	int bytes_sent = send_all(socket_desc, &stp_packet, sizeof(stp_packet));

	return bytes_sent;
}

// Parse the payload type and return its string representation
string parse_payload_type(uint8_t type) {
    switch (type) {
        case PAYLOAD_INT:
			return "INT";
        case PAYLOAD_SHORT_REAL:
			return "SHORT_REAL";
        case PAYLOAD_FLOAT:
			return "FLOAT";
        case PAYLOAD_STRING:
			return "STRING";
        default:
			return "UNKNOWN";
    }
}

// Parse an integer payload and print its value
void parse_payload_int(struct stp *stp_packet) {
	uint8_t *topic = stp_packet->subs.ttp_packet.topic;
	uint8_t type = stp_packet->subs.ttp_packet.payload_type;
	struct payload_int *p = (struct payload_int *)stp_packet->subs.ttp_packet.payload;

	int value = ntohl(p->data);

	if (p->sign && value != 0) {
		printf("%s:%d - %s - %s - -%d\n",
			   inet_ntoa(stp_packet->subs.sender_ip),
			   ntohs(stp_packet->subs.sender_port),
			   topic,
			   parse_payload_type(type).c_str(),
			   value);
	} else {
		printf("%s:%d - %s - %s - %d\n",
			   inet_ntoa(stp_packet->subs.sender_ip),
			   ntohs(stp_packet->subs.sender_port),
			   topic,
			   parse_payload_type(type).c_str(),
			   value);
	}
}

// Parse a short real payload and print its value
void parse_payload_short_real(struct stp *stp_packet) {
	uint8_t *topic = stp_packet->subs.ttp_packet.topic;
	uint8_t type = stp_packet->subs.ttp_packet.payload_type;
	struct payload_short_real *p = (struct payload_short_real *)stp_packet->subs.ttp_packet.payload;

	float value = ntohs(p->data) / 100.0;

	printf("%s:%d - %s - %s - %.2f\n",
		   inet_ntoa(stp_packet->subs.sender_ip),
		   ntohs(stp_packet->subs.sender_port),
		   topic,
		   parse_payload_type(type).c_str(),
		   value);
}

// Parse a float payload and print its value
void parse_payload_float(struct stp *stp_packet) {
	uint8_t *topic = stp_packet->subs.ttp_packet.topic;
	uint8_t type = stp_packet->subs.ttp_packet.payload_type;
	struct payload_float *p = (struct payload_float *)stp_packet->subs.ttp_packet.payload;

	double value = ntohl(p->data) / pow(10, p->abs_exponent);

	if (p->sign && value != 0) {
		printf("%s:%d - %s - %s - -%f\n",
			   inet_ntoa(stp_packet->subs.sender_ip),
			   ntohs(stp_packet->subs.sender_port),
			   topic,
			   parse_payload_type(type).c_str(),
			   value);
	} else {
		printf("%s:%d - %s - %s - %f\n",
			   inet_ntoa(stp_packet->subs.sender_ip),
			   ntohs(stp_packet->subs.sender_port),
			   topic,
			   parse_payload_type(type).c_str(),
			   value);
	}
}

// Parse a string payload and print its value
void parse_payload_string(struct stp *stp_packet) {
	uint8_t *topic = stp_packet->subs.ttp_packet.topic;
	uint8_t type = stp_packet->subs.ttp_packet.payload_type;
	uint8_t *data = stp_packet->subs.ttp_packet.payload;

	printf("%s:%d - %s - %s - %s\n",
		   inet_ntoa(stp_packet->subs.sender_ip),
		   ntohs(stp_packet->subs.sender_port),
		   topic,
		   parse_payload_type(type).c_str(),
		   data);
}

// Match a topic against a pattern
bool match_topic(string topic, string pattern) {
    if (topic == pattern || pattern == "*") {
		return true;
	}

	stringstream tss(topic);
	stringstream pss(pattern);

	vector<string> topic_parts;
	vector<string> pattern_parts;

	string part;
	while (getline(tss, part, '/')) {
		topic_parts.push_back(part);
	}

	while (getline(pss, part, '/')) {
		pattern_parts.push_back(part);
	}

	long unsigned int i = 0, j = 0;
	while (i < topic_parts.size() && j < pattern_parts.size()) {
		// Check a match on a single level either by exact matching or by using the wildcard '+'
		if (topic_parts[i] == pattern_parts[j] || pattern_parts[j] == "+") {
			i++;
			j++;
			continue;
		}
		// Check if the pattern part is a wildcard '*'
		if (pattern_parts[j] == "*") {
			j++;
			// If there are no more pattern parts, we can match all rest of topic
			if (j == pattern_parts.size()) {
				return true;
			}
			// Skip all topic parts until we find the next match with the pattern
			while (i < topic_parts.size() && topic_parts[i] != pattern_parts[j]) {
				i++;
			}
			// If we reach the end of topic parts, we didn't find a match
			if (i == topic_parts.size()) {
				return false;
			}
		} else {
			return false;
		}
	}
	// If we didn't match all parts, we didn't find a match
	if (i < topic_parts.size() || j < pattern_parts.size()) {
		return false;
	}
	return true;
}
