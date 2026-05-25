#include <boost/asio.hpp>
#include <iostream>
#include <algorithm>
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

	buf.consume(buf.size());
	return line;
}

void session(tcp::socket socket) {
    try {
        boost::system::error_code ec;

        string line = read_line(socket, ec);

        cout << "Received from a client: " << line;

        transform(line.begin(), line.end(), line.begin(),
                  [](unsigned char c) { return std::toupper(c); });

        boost::asio::write(socket, boost::asio::buffer(line), ec);
        if (ec) {
            cerr << "Error sending data: " << ec.message() << endl;
            return;
        }
        cout << "Message sent back." << endl;

        socket.shutdown(tcp::socket::shutdown_both, ec);
    }
    catch (std::exception& e) {
        cerr << "Exception in session: " << e.what() << endl;
    }
}

void server(boost::asio::io_context& io_context, unsigned short port) {
    tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));
    cout << "yo yo yey Server started on port " << port << endl;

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
