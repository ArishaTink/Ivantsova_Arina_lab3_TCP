#include <boost/asio.hpp>
#include <iostream>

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

int main() {
    try {
        boost::asio::io_context io_context;
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("127.0.0.1", "12345");

        tcp::socket socket(io_context);
        boost::asio::connect(socket, endpoints);
        cout << "Connected to the server!" << endl;

        string message = "ping\n";

        boost::system::error_code ec;
        boost::asio::write(socket, boost::asio::buffer(message), ec);
        if (ec) {
            cerr << "Error sending: " << ec.message() << endl;
            return 1;
        }

        string line = read_line(socket, ec);

        if (ec) {
            cerr << "Error reading response: " << ec.message() << endl;
        } else {
            cout << "Server replied: " << line << endl;
        }

        boost::system::error_code shutdown_ec;
        socket.shutdown(tcp::socket::shutdown_both, shutdown_ec);
    }
    catch (std::exception& e) {
        cerr << "Exception: " << e.what() << endl;
    }
    return 0;
}
