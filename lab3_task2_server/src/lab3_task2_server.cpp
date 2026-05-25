#include <boost/asio.hpp>
#include <iostream>
#include <algorithm>
#include <sstream>
#include <string>
#include <cctype>

using boost::asio::ip::tcp;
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

void process_and_reply(tcp::socket socket, std::string line) {
	boost::system::error_code ec;
	int sum = 0;
	int num;
	char ch;

	std::istringstream iss(line);

	while (iss) {
		if (iss >> num) {
			sum += num;
		} else {
			iss.clear();
			iss >> ch;
		}
	}

	boost::asio::write(socket, boost::asio::buffer(std::to_string(sum) + "\n"), ec);
	if (ec) {
		cerr << "Error sending data: " << ec.message() << endl;
		return;
	}
	cout << "Message sent back." << endl;

	socket.shutdown(tcp::socket::shutdown_both, ec);
}

void session(tcp::socket socket)
{
    try {
        boost::system::error_code ec;
        std::string line = read_line(socket, ec);

        if (ec) {
            cerr << "Error receiving data: " << ec.message() << endl;
            return;
        }

        cout << "Received from client: " << line << endl;

        boost::asio::post(
            [socket = std::move(socket), line = std::move(line)]() mutable
            {
                process_and_reply(std::move(socket), std::move(line));
            });
    }
    catch (const std::exception& e) {
        cerr << "Exception in session: " << e.what() << endl;
    }
}

void server(boost::asio::io_context& io_context, unsigned short port) {
    tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));
    cout << "meow Server started on port " << port << endl;

    for (;;) {
        tcp::socket socket(io_context);
        acceptor.accept(socket);
        cout << "Client connected!" << endl;
        session(std::move(socket));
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
