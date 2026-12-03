#include "Client.h"

void Client::connect() {

	
	if (socket == nullptr) {

		socket = std::make_unique<sf::TcpSocket>();
	}

	if (socket->connect(*sf::IpAddress::fromString("164.11.77.4"), 53000) == sf::Socket::Status::Done) {
		std::cout << "You're connected!" << std::endl;
		connected = true;
	}
	else {
		std::cout << "failed to connect to 164.11.77.4::53000" << std::endl;
	}
}

void Client::input() {

	while (running) {
		std::string str;
		std::getline(std::cin, str);
		std::cin.clear();
		sf::Packet packet = PacketUtil::packData(str);

		if (connected) {
			
			socket->send(packet);
		}
	}
	
}

void Client::run() {

	running = true;
	std::thread input_thread([&] {input(); });
	input_thread.detach();

	while (running) {

		char static_buffer[1028];
		sf::Packet packet;
		while (connected) {
			std::size_t received;
			sf::Socket::Status status = socket->receive(packet);
			if (status == sf::Socket::Status::Disconnected) {
				connected = false;
				std::cout << "Clean Disconnection" << std::endl;
				socket->disconnect();
				break;
			}
			else {
				
				std::string str;
				PacketUtil::unpackData(packet, str);
				if (str.length() > 0) {
					std::cout << str << std::endl;
				}
				
			}
		}
	}
}
