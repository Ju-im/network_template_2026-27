#include "Game.h"
#include "Tile.h"

#include <iostream>

Game::Game(sf::RenderWindow& game_window)
    : window(game_window)
{
}

Game::~Game()
{
}

bool Game::init()
{
    board = std::make_shared<Board>(window);
    board->init();

    host_text.setString("Host Game");
    host_text.setCharacterSize(50);
    host_text.setPosition({ 900.f, 300.f });

    join_text.setString("Join Game");
    join_text.setCharacterSize(50);
    join_text.setPosition({ 900.f, 400.f });

    send_text.setString("Send");
    send_text.setCharacterSize(50);
    send_text.setPosition({ 900.f, 500.f });

    recorder.start();
    return true;
}

void Game::update(float dt)
{
    if (connected && !as_started)
    {
        as = std::make_unique<AudioServer>(recorder, screen_recoder);
        as->init();

        server_thread = std::thread([this] { as->input(); });
        server_thread.detach();

        as_started = true;
        screenCaptureTimer = 0.1f; // Capture the first frame immediately.
    }

    // Capture at approximately 10 frames per second.
    // Capture and JPEG encoding happen on the game thread; network sending
    // happens on the AudioServer thread.
    if (as_started)
    {
        screenCaptureTimer += dt;

        if (screenCaptureTimer >= 0.1f)
        {
            screenCaptureTimer = 0.f;

            sf::Texture texture(window.getSize());
            texture.update(window);

            image = texture.copyToImage();

            if (screen_recoder.setScreen(image))
                screen_recoder.onProcessSamples();
        }
    }

    std::vector<Move> moves = board->update();

    if (!moves.empty())
    {
        if (server != nullptr)
        {
            sf::Packet packet =
                PacketUtil::packData("", moves.back().og, moves.back().dest);
            server->send_move(packet);
        }
        else if (client != nullptr)
        {
            sf::Packet packet =
                PacketUtil::packData("", moves.back().og, moves.back().dest);
            client->send_move(packet);
        }
    }
}

void Game::render()
{
    window.draw(host_text);
    window.draw(join_text);
    board->render();
}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{
    const sf::Vector2f mousePos = window.mapPixelToCoords(event->position);

    if (gs == MENU)
    {
        if (host_text.getGlobalBounds().contains(mousePos))
        {
            gs = PLAY;
            std::cout << "Creating server\n";

            server = std::make_unique<Server>(board);
            server->init();

            tcp_server_thread = std::thread([this] {
                server->run(connected);
            });
            tcp_server_thread.detach();
        }
        else if (join_text.getGlobalBounds().contains(mousePos))
        {
            gs = PLAY;
            std::cout << "Attempting to connect to Server\n";

            client = std::make_unique<Client>(board);
            client->connect();

            tcp_client_thread = std::thread([this] {
                client->run();
            });
            tcp_client_thread.detach();

            ac = std::make_unique<AudioClient>();
            ac->connect();

            client_thread = std::thread([this] {
                ac->run();
            });
            client_thread.detach();
        }
    }

    board->mouseButtonPressed(event);
}

void Game::mouseButtonReleased(const sf::Event::MouseButtonReleased* event)
{
    board->mouseButtonReleased(event);
}

void Game::keyPressed(const sf::Event::KeyPressed* event)
{
    if (event->scancode == sf::Keyboard::Scancode::W && as)
        as->recordingFinished = false;
}

void Game::keyReleased(const sf::Event::KeyReleased* event)
{
    if (event->scancode == sf::Keyboard::Scancode::W && as)
    {
        recorder.stop();
        as->recordingFinished = true;
    }
}

void Game::mouseMoved(const sf::Event::MouseMoved* event)
{
    board->mouseMoved(event);
}

void Game::renderScreenShare(sf::RenderWindow& target)
{
    /*rect.setFillColor(sf::Color::Red);
    rect.setSize({ 500.f, 500.f });
    rect.setPosition({ 300.f, 300.f });
    target.draw(rect);*/
    sf::Image ig = ac->decodedImage;
    const sf::Vector2u size = ig.getSize();

    if (size.x == 0 || size.y == 0)
    {
        std::cout << "ScreenShareRecorder: received an empty image\n";
        screen_share = false;
        return;
    }
    else {
        screen_share = true;
        sf::Texture texture;
        texture.loadFromImage(ig);
        sf::Sprite *sprite;
        sprite->setTexture(texture, true); // true = use texture as sprite

        target.draw(*sprite);
    }

}
