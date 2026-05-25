#include <boost/asio.hpp>
#include <iostream>
#include <algorithm>
#include <sstream>
#include <string>
#include <memory>
#include <cctype>


using boost::asio::ip::tcp;
using namespace boost::asio;
using namespace std;

std::string read_line(tcp::socket& socket, boost::system::error_code& ec) {
	boost::asio::streambuf buf;
	boost::asio::read_until(socket, buf, '\n', ec);
	if (ec && ec != boost::asio::error::eof) {
		cerr << "Error receiving data: " << ec.message() << endl;
		return {};
	}
	std::string line(
		boost::asio::buffers_begin(buf.data()),
		boost::asio::buffers_end(buf.data())
	);

	while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
	        line.pop_back();
	    }

	buf.consume(buf.size());
	return line;
}

void process_and_reply(std::shared_ptr<tcp::socket> socket, std::shared_ptr<boost::asio::steady_timer> timer) {
	std::string response = "pong\n";
	timer->expires_after(std::chrono::seconds(3));

	timer->async_wait([socket, timer, response]
					  (const boost::system::error_code& ec) mutable {
		if (ec) {
			cerr << "Timer error: " << ec.message() << endl;
			return;
		}

		boost::system::error_code write_ec;
		boost::asio::write(*socket, boost::asio::buffer(response), write_ec);

		if (write_ec) {
			cerr << "Delayed write error: " << write_ec.message() << endl;
		} else {
			cout << "Delayed pong sent." << endl;
		}

		boost::system::error_code shutdown_ec;
		socket->shutdown(tcp::socket::shutdown_both, shutdown_ec);
	});
}

void session(std::shared_ptr<tcp::socket> socket)
{
    try {
        boost::system::error_code ec;
        std::string line = read_line(*socket, ec);

        if (ec) {
            cerr << "Error receiving data: " << ec.message() << endl;
            return;
        }

        cout << "Received from client: " << line << endl;

        auto timer = std::make_shared<boost::asio::steady_timer>(socket->get_executor());

        boost::asio::post(
            [socket, timer]() mutable
            {
                process_and_reply(std::move(socket), std::move(timer));
            });
    }
    catch (const std::exception& e) {
        cerr << "Exception in session: " << e.what() << endl;
    }
}

void server(boost::asio::io_context& io_context, unsigned short port) {
    tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));
    cout << "heyyy Server started on port " << port << endl;

    std::function<void()> do_accept = [&]() {
            acceptor.async_accept(
                [&io_context, &do_accept](boost::system::error_code ec, tcp::socket socket) {
                    if (!ec) {
                        cout << "Client connected!" << endl;
                        auto shared_socket = std::make_shared<tcp::socket>(std::move(socket));

                        session(shared_socket);
                    } else {
                        cerr << "Accept error: " << ec.message() << endl;
                    }
                    do_accept();
                });
        };

    do_accept();

    std::vector<std::thread> threads;

    unsigned int thread_count = std::thread::hardware_concurrency() * 2;

    for (unsigned int i = 0; i < thread_count; ++i) {
    	threads.emplace_back([&io_context]() {
    		io_context.run();
    	});
    }

    for (auto& t : threads) {
    	if (t.joinable()) t.join();
    }
}

int main() {
    try {
        boost::asio::io_context io_context;
        server(io_context, 12345);
    } catch (std::exception& e) {
        cerr << "Exception: " << e.what() << endl;
    }
    return 0;
}
