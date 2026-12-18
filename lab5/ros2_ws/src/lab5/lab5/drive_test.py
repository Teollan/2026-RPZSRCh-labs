import rclpy
from geometry_msgs.msg import Twist
from nav_msgs.msg import Odometry
from rclpy.clock import Clock
from rclpy.duration import Duration
from rclpy.node import Node
from rclpy.parameter import Parameter

SPEED = 0.2  # m/s
DRIVE_TIME = 3.0  # s
TOLERANCE = 0.05  # m

COMMAND_PERIOD = 0.05  # s
STOPPED_SPEED = 1e-3  # m/s
TIMEOUT = 30.0  # s

class DriveTest(Node):

    def __init__(self):
        super().__init__(
            'drive_test',
            parameter_overrides=[Parameter('use_sim_time', value=True)])

        self.odom = None

        self.cmd_pub = self.create_publisher(Twist, 'cmd_vel', 10)
        self.create_subscription(Odometry, 'odom', self.on_odom, 10)

    def on_odom(self, msg):
        self.odom = msg

    def spin_until(self, condition, what):
        wall = Clock()
        end = wall.now() + Duration(seconds=TIMEOUT)

        while not condition():
            if wall.now() > end:
                raise TimeoutError(f'timed out waiting for {what}')
            
            rclpy.spin_once(self, timeout_sec=0.1)

    def x(self):
        return self.odom.pose.pose.position.x

    def speed(self):
        return abs(self.odom.twist.twist.linear.x)

    def wait_until_ready(self):
        self.spin_until(
            lambda: self.odom is not None,
            '/odom')

        self.spin_until(
            lambda: self.cmd_pub.get_subscription_count() > 0,
            'a /cmd_vel subscriber (ros_gz_bridge)')

        self.spin_until(
            lambda: self.get_clock().now().nanoseconds > 0,
            '/clock')

        self.wait_until_stopped()

    def wait_until_stopped(self):
        self.spin_until(
            lambda: self.speed() < STOPPED_SPEED,
            'the robot to stand still',)

    def drive(self, speed, duration):
        cmd = Twist()
        cmd.linear.x = speed

        end = self.get_clock().now() + Duration(seconds=duration)
        next_send = self.get_clock().now()

        while self.get_clock().now() < end:
            if self.get_clock().now() >= next_send:
                self.cmd_pub.publish(cmd)
                next_send += Duration(seconds=COMMAND_PERIOD)
            
            rclpy.spin_once(self, timeout_sec=0.01)

        self.cmd_pub.publish(Twist())


def main():
    rclpy.init()
    node = DriveTest()

    try:
        node.wait_until_ready()
        x_init = node.x()
        node.get_logger().info(f'initial x = {x_init:.4f} m')

        node.get_logger().info(f'driving at {SPEED} m/s for {DRIVE_TIME} s')
        node.drive(SPEED, DRIVE_TIME)
        node.wait_until_stopped()

        x_new = node.x()
        expected = x_init + SPEED * DRIVE_TIME
        error = x_new - expected

        node.get_logger().info(
            f'new x = {x_new:.4f} m, expected {expected:.4f} m, '
            f'error {error:+.4f} m (tolerance ±{TOLERANCE} m)')

        assert abs(error) <= TOLERANCE, (
            f'robot moved {x_new - x_init:.4f} m, expected '
            f'{SPEED * DRIVE_TIME:.2f} ± {TOLERANCE} m')
        
        node.get_logger().info('PASS')
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
