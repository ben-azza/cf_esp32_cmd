import time
import rclpy
from crazyflie_py import Crazyswarm
from std_msgs.msg import Empty, Bool
 
 
def main():
    swarm = Crazyswarm()
    timeHelper = swarm.timeHelper
    cf = swarm.allcfs.crazyflies[0]
 
    led_pub = swarm.allcfs.create_publisher(Bool, '/esp32/led_cmd', 10)
    state = {'flying': False}
 
    def set_led(on: bool):
        msg = Bool()
        msg.data = on
        led_pub.publish(msg)
 
    def button_callback(msg):
        if not state['flying']:
            print(">>> Bouton pressé : décollage")
            set_led(True)
            cf.takeoff(targetHeight=0.2, duration=2.0)
            time.sleep(2.5)
            state['flying'] = True
        else:
            print(">>> Bouton pressé : atterrissage")
            cf.land(targetHeight=0.02, duration=2.0)
            time.sleep(2.5)
            set_led(False)
            state['flying'] = False
 
    swarm.allcfs.create_subscription(
        Empty, '/esp32/button_press', button_callback, 10)
 
    print("En attente d'appuis sur le bouton ESP32 (Ctrl+C pour quitter)...")
    while rclpy.ok():
        rclpy.spin_once(swarm.allcfs, timeout_sec=0.1)
 
 
if __name__ == '__main__':
    main()