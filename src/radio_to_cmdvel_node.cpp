#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "rc_receiver/msg/radio.hpp"

class RadioToCmdVel : public rclcpp::Node
{
public:
    RadioToCmdVel()
    : Node("radio_to_cmdvel_node")
    {
        // Publisher: /cmd_vel
        cmd_vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);

        // Subscriber: /rc_channels
        radio_sub_ = this->create_subscription<rc_receiver::msg::Radio>(
            "rc_channels", 10,
            std::bind(&RadioToCmdVel::radio_callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "rc_channels → cmd_vel node started");
    }

private:
    void radio_callback(const rc_receiver::msg::Radio::SharedPtr msg)
    {
        geometry_msgs::msg::Twist twist;

        // ch2 → linear.x , ch4 → angular.z
        double lin = normalize_channel(msg->ch2);
        double ang = normalize_channel(msg->ch4);

        twist.linear.x  = lin * max_linear_vel_;
        twist.angular.z = ang * max_angular_vel_;

        cmd_vel_pub_->publish(twist);
    }

    double normalize_channel(int32_t ch_value)
    {
        // Deadzone check
        if (ch_value >= deadzone_min_ && ch_value <= deadzone_max_)
            return 0.0;

        // Inverted map range: min_in → +1, max_in → -1
        double norm = (center_ - static_cast<double>(ch_value)) / (center_ - min_in_);
        
        if (norm > 1.0) norm = 1.0;
        if (norm < -1.0) norm = -1.0;

        return norm;
    }

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
    rclcpp::Subscription<rc_receiver::msg::Radio>::SharedPtr radio_sub_;

    // RC channel ranges
    const double min_in_ = 368.0;
    const double max_in_ = 1680.0;
    const double center_ = 1020.0;   // center around deadzone
    const double deadzone_min_ = 1000.0;
    const double deadzone_max_ = 1040.0;

    // Robot speed limits (adjust to the robot)
    double max_linear_vel_  = 0.5;  // m/s
    double max_angular_vel_ = 1.0; //1.68;  // rad/s
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<RadioToCmdVel>());
    rclcpp::shutdown();
    return 0;
}
