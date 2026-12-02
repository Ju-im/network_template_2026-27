#pragma once
#include <SFML/Network.hpp>
#include <atomic>
#include<iostream>
#include <thread>
#include "PacketUtil.h"
class Client
{
public:
	void connect();
	void input();
	void run();
	sf::Packet packData(std::string _string, sf::Vector2f _og, sf::Vector2f _destination);
	sf::Packet unpackData(sf::Packet _packet, std::string& _string, sf::Vector2f& _og, sf::Vector2f& _destination);
	void listen();
	void init();
	std::atomic<bool> running = false;
	std::atomic<bool> connected = false;
private:
	std::unique_ptr<sf::TcpSocket> socket;
	

};
