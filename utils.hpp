#pragma once

#include "protocols.hpp"

struct payload_int {
	uint8_t sign;
	uint32_t data;
} __attribute__((packed));

struct payload_short_real {
	uint16_t data;
} __attribute__((packed));

struct payload_float {
	uint8_t sign;
	uint32_t data;
	uint8_t abs_exponent;
} __attribute__((packed));

// Socket creation functions
int create_udp_server_socket(int port);
int create_tcp_server_socket(int port);
int create_tcp_client_socket(struct sockaddr_in *server_addr, int server_port, char *server_ip);

// Socket communication functions
int send_all(int sockfd, void *buffer, int len);
int recv_all(int sockfd, void *buffer, size_t len);
int send_stp_request(int socket_desc, uint8_t req_type, char *client_id, char *topic);

// Packet parsing functions
std::string parse_payload_type(uint8_t type);
void parse_payload_int(struct stp *stp_packet);
void parse_payload_short_real(struct stp *stp_packet);
void parse_payload_float(struct stp *stp_packet);
void parse_payload_string(struct stp *stp_packet);

// Topic matching function
bool match_topic(std::string topic, std::string pattern);
