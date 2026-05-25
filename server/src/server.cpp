#include <iostream>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <boost/asio/strand.hpp>
//#include <boost/asio/make_strand.hpp>
using namespace std;
using namespace boost::asio::ip;
using namespace boost::asio;

class Session : public std::enable_shared_from_this<Session> {
public:
	Session(tcp::socket socket, boost::asio::strand<boost::asio::any_io_executor> strand, std::vector<std::string>& log_storage, std::atomic<int>& message_counter):
		socket_(std::move(socket)),
		strand_(std::move(strand)),
		log_(log_storage),
		message_counter_(message_counter){}

	void start() {
		do_read();
	}

private:
	void do_read() {
		auto self(shared_from_this());

		socket_.async_read_some(buffer_.prepare(1024),
		    boost::asio::bind_executor(strand_,
		        [this, self](boost::system::error_code ec, std::size_t length) {
		            if (!ec) {
		                buffer_.commit(length);

		                std::string message(
		                    boost::asio::buffers_begin(buffer_.data()),
		                    boost::asio::buffers_begin(buffer_.data()) + length
		                );

		                std::cout << "Received: " << message << endl;

		                ++message_counter_;
		                std::cout << "Total messages: " << message_counter_.load() << endl;

		                buffer_.consume(length);

		                handle_request(message);
		            } else {
		                std::cerr << "Read error: " << ec.message() << std::endl;
		            }
		        }));
	}

	void handle_request(const std::string& request) {
	    auto self = shared_from_this();

	    try {
	        int number = std::stoi(request);

	        boost::asio::post(
	            [this, self = shared_from_this(), number]() {
	                uint64_t result = 1;
	                for (int i = 2; i <= number; ++i)
	                    result *= i;

	                std::string response = "Factorial: " + std::to_string(result) + "\n";

	                boost::asio::dispatch(
	                    strand_,
	                    [this, self, response = std::move(response)]() mutable {
	                        log_.push_back(response);
	                        std::cout << "Logged: " << response << endl;
	                        do_write(std::move(response));
	                    });
	            });
	    }
	    catch (...) {
	        do_write("Error: invalid number\n");
	    }
	}

	void do_write(const std::string response) {
		auto self(shared_from_this());
		auto shared_response = std::make_shared<std::string>(std::move(response));

		socket_.async_write_some(buffer(*shared_response), boost::asio::bind_executor(strand_,
				[this, self, shared_response](boost::system::error_code ec, std::size_t /*length*/) {
		}));


	}

	boost::asio::ip::tcp::socket socket_;
	boost::asio::strand<boost::asio::any_io_executor> strand_;
	boost::asio::streambuf buffer_;
	std::vector<std::string>& log_;
	std::atomic<int>& message_counter_;
};

class Server {
	public:
	Server(boost::asio::io_context& io_context, short port)
	    : acceptor_(io_context, tcp::endpoint(tcp::v4(), port)),
	      strand_(make_strand(io_context))
	{
	    do_accept();
	}

	const std::vector<std::string>& get_logs() const { return log_storage_; }

	private:
	void do_accept() {
		acceptor_.async_accept(
				[this](boost::system::error_code ec, boost::asio::ip::tcp::socket socket) {
			if (!ec) {
				std::make_shared<Session>(std::move(socket), strand_, log_storage_, global_message_count_)->start();
				}
			do_accept();
		});
	}

	boost::asio::ip::tcp::acceptor acceptor_;
	boost::asio::strand<boost::asio::any_io_executor> strand_;
	std::vector<std::string> log_storage_;
	std::atomic<int> global_message_count_{0};
};

int main() {
    try {
        boost::asio::io_context io_context;

        Server server(io_context, 12345);

        std::cout << "Server started on port 12345" << endl;

        int thread_count;
        cout << "Number of threads: ";
        cin >> thread_count;

        if (thread_count <= 0) thread_count = 2;

        std::cout << "Starting " << thread_count << " threads" << endl;

        std::vector<std::thread> threads;

        for (int i = 0; i < thread_count; ++i) {
            threads.emplace_back([&io_context]() {
                io_context.run();
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }

    return 0;
}
