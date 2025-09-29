#include <iostream>
#include <memory>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <deque>

#include "rclcpp/rclcpp.hpp"
#include "rc_receiver/msg/radio.hpp"

using json = nlohmann::json;
using namespace std::chrono_literals;

class RCReceiver : public rclcpp::Node
{
public:
    RCReceiver(const std::string &serial_port)
    : Node("rc_receiver_node")
    {
        // Open serial
        fd_ = open(serial_port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd_ < 0) {
            RCLCPP_ERROR(this->get_logger(), "Failed to open %s", serial_port.c_str());
            throw std::runtime_error("Serial open failed");
        }

        // Configure serial
        fcntl(fd_, F_SETFL, 0);
        struct termios conf_tio;
        tcgetattr(fd_, &conf_tio);
        cfsetispeed(&conf_tio, B115200);
        cfsetospeed(&conf_tio, B115200);
        conf_tio.c_lflag &= ~(ECHO | ICANON);
        conf_tio.c_cc[VMIN] = 0;
        conf_tio.c_cc[VTIME] = 0;
        tcsetattr(fd_, TCSANOW, &conf_tio);

        // Publisher
        radio_pub_ = this->create_publisher<rc_receiver::msg::Radio>("rc_channels", 10);

        // Timer for polling
        timer_ = this->create_wall_timer(
            5ms, std::bind(&RCReceiver::timer_callback, this)); // fast polling
    }

private:
    void timer_callback()
    {
        char buf[512];
        int len = read(fd_, buf, sizeof(buf));
        if (len <= 0) return;

        // Append received data to buffer
        for (int i = 0; i < len; i++) buffer_.push_back(buf[i]);

        // Debug print buffer (optional)
        // std::string dbg(buffer_.begin(), buffer_.end());
        // RCLCPP_INFO(this->get_logger(), "Buffer size=%zu: %s", buffer_.size(), dbg.c_str());

        // Extract complete JSON frames { ... }
        while (true) {
            auto start_it = std::find(buffer_.begin(), buffer_.end(), '{');
            if (start_it == buffer_.end()) {
                // No start found, discard garbage
                buffer_.clear();
                break;
            }

            auto end_it = std::find(start_it, buffer_.end(), '}');
            if (end_it == buffer_.end()) break; // incomplete frame, wait for more data

            // Extract frame string
            std::string frame(start_it, end_it + 1);

            try {
                auto j = json::parse(frame);

                rc_receiver::msg::Radio msg;
                msg.ch1  = j.value("ch1", 0);
                msg.ch2  = j.value("ch2", 0);
                msg.ch3  = j.value("ch3", 0);
                msg.ch4  = j.value("ch4", 0);
                msg.ch5  = j.value("ch5", 0);
                msg.ch6  = j.value("ch6", 0);
                msg.ch7  = j.value("ch7", 0);
                msg.ch8  = j.value("ch8", 0);
                msg.ch9  = j.value("ch9", 0);
                msg.ch10 = j.value("ch10", 0);
                msg.failsafe   = j.value("failsafe", false);
                msg.lost_frame = j.value("lost_frame", false);
                msg.battery_voltage = j.value("battery_voltage", -1.0f);
                msg.battery_percent = j.value("battery_percent", -1.0f);

                radio_pub_->publish(msg);

                RCLCPP_INFO(this->get_logger(),
                            "RC ch1-10: %d %d %d %d %d %d %d %d %d %d | FS:%d LF:%d | battery: %f %f",
                            msg.ch1, msg.ch2, msg.ch3, msg.ch4, msg.ch5,
                            msg.ch6, msg.ch7, msg.ch8, msg.ch9, msg.ch10,
                            msg.failsafe, msg.lost_frame, msg.battery_voltage, msg.battery_percent);

            } catch (const std::exception &e) {
                RCLCPP_WARN(this->get_logger(), "JSON parse error: %s", e.what());
            }

            // Remove processed frame from buffer
            buffer_.erase(buffer_.begin(), end_it + 1);
        }
    }

    int fd_;
    std::deque<char> buffer_;
    rclcpp::Publisher<rc_receiver::msg::Radio>::SharedPtr radio_pub_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    if (argc < 2) {
        std::cerr << "Usage: rc_receiver_node <serial_port>" << std::endl;
        return 1;
    }
    auto node = std::make_shared<RCReceiver>(argv[1]);
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
