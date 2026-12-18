<p align="center"><b>МОНУ НТУУ КПІ ім. Ігоря Сікорського ФПСПМ СПіСКС</b></p>

<p align="center">
<b>Звіт з лабораторної роботи 5</b><br/>
"Фізична симуляція та тестування поведінки робота в Gazebo"<br/>
дисципліни "Розробка ПЗ систем реального часу"
</p>

<p align="right"><b>Студент</b>: Козлов Сергій Олександрович група КВ-33</p>
<p align="right"><b>Рік</b>: 2026</p>

## Мета роботи
Ознайомитися з принципами фізичної симуляції роботів у середовищі Gazebo, навчитися налаштовувати зв'язок між ROS 2 та Gazebo (через ros_gz_bridge), розробляти прості тестові скрипти/вузли для перевірки виконання команд руху та перевіряти отримання сенсорних даних (одометрія /odom або стан суглобів /joint_states) у прихованому (headless) режимі без перевантаження складними CI/CD конвеєрами.

## Виконання Роботи

### 5.1 Запуск віртуального світу та робота в Gazebo

#### Запустити готовий launch-файл для завантаження робота у віртуальне середовище Gazebo (наприклад, двоколісний мобільний робот TurtleBot3 або проста робототехнічна платформа з репозиторію https://github.com/ROBOTIS-GIT/turtlebot3_simulations).

**Запуск**

```bash
ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py
```

![TurtleBot3 у світі turtlebot3_world](turtlebot3_world.png)

### 5.2 Конфігурація та перевірка мосту ros_gz_bridge

#### Запустити вузол-міст ros_gz_bridge для трансляції команд керування швидкості /cmd_vel у Gazebo та отримання даних одометрії /odom (або стану суглобів /joint_states) назад у ROS 2. Перевірити наявність та активність тем за допомогою утиліт CLI (ros2 topic list, ros2 topic echo /odom).

Створимо launch-файл (див. `sim.launch.py`), що запускає той самий світ, створює робота та запускає `robot_state_publisher` і `ros_gz_bridge`.

```bash
ros2 launch lab5 sim.launch.py
```

Налаштуємо параметри мосту ROS-Gazebo наступним чином:

```yaml
- topic_name: clock
  ros_type_name: rosgraph_msgs/msg/Clock
  gz_type_name: gz.msgs.Clock
  direction: GZ_TO_ROS

- topic_name: cmd_vel
  ros_type_name: geometry_msgs/msg/Twist
  gz_type_name: gz.msgs.Twist
  direction: ROS_TO_GZ

- topic_name: odom
  ros_type_name: nav_msgs/msg/Odometry
  gz_type_name: gz.msgs.Odometry
  direction: GZ_TO_ROS

- topic_name: joint_states
  ros_type_name: sensor_msgs/msg/JointState
  gz_type_name: gz.msgs.Model
  direction: GZ_TO_ROS

- topic_name: tf
  ros_type_name: tf2_msgs/msg/TFMessage
  gz_type_name: gz.msgs.Pose_V
  direction: GZ_TO_ROS
```

```bash
ros2 topic list
ros2 topic echo /odom
ros2 topic pub -r 10 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}, angular: {z: 0.5}}"
```

![Перевірка тем моста](bridge_topics.png)

Після запуску публікації в `/cmd_vel` робот у Gazebo рухається по колу, а координати в `/odom` змінюються відповідно.

### 5.3 Розробка простого тестового вузла перевірки руху

#### Написати C++ або Python тестовий скрипт/вузол, який: 1) фіксує початкову позицію робота по осі X за даними /odom; 2) публікує команду лінійної швидкості (v = 0.2 м/с) у тему /cmd_vel протягом 3 секунд; 3) зчитує нову позицію та перевіряє за допомогою асерції (EXPECT_NEAR(x_new, x_init + 0.6, 0.05) у GTest або assert у Python), що робот дійсно перемістився на відстань 0.6 м з урахуванням допустимої похибки.

Тестовий вузол `drive_test` написано на Python (rclpy).

```python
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
```

```python
x_new = node.x()
expected = x_init + SPEED * DRIVE_TIME
error = x_new - expected

assert abs(error) <= TOLERANCE, (
    f'robot moved {x_new - x_init:.4f} m, expected '
    f'{SPEED * DRIVE_TIME:.2f} ± {TOLERANCE} m')
```

```bash
ros2 launch lab5 sim.launch.py
ros2 run lab5 drive_test
```

![Тестовий вузол drive_test](drive_test.png)

### 5.4 Запуск тесту у прихованому (Headless) режимі

#### Модифікувати запуск симуляції, вимкнувши візуальне вікно Gazebo GUI (наприклад, аргумент gui:=false або headless:=true), та переконатися у швидкому й успішному проходженні тестового скрипту в консолі.

`sim.launch.py` підтримує запуск в прихованому режимі за допомогою аргумента `gui:=false`. Аргумент `test_drive:=true` запускає `drive_test` разом із симуляцією.

```python
drive_test = Node(
    package='lab5',
    executable='drive_test',
    output='screen',
    on_exit=Shutdown(reason='drive_test finished'),
    condition=IfCondition(test_drive))
```

```bash
ros2 launch lab5 sim.launch.py gui:=false test_drive:=true
```

![Тест у прихованому режимі](drive_test_headless.png)

<!-- listing
ros2_ws/src/lab5/launch/sim.launch.py
ros2_ws/src/lab5/config/bridge.yaml
ros2_ws/src/lab5/lab5/drive_test.py
ros2_ws/src/lab5/setup.py
ros2_ws/src/lab5/package.xml
-->

## Висновки

В рамках лабораторної роботи було проведено фізичну симуляцію мобільного робота TurtleBot3 в Gazebo Sim та перевірено його рух простим симуляційним тестом.

Було налаштовано зв'язок між ROS 2 та Gazebo через `ros_gz_bridge`, що дозволило отримувати дані одометрії (`/odom`) та стану суглобів (`/joint_states`) та передавати роботу команди зміни швидкості руху (`/cmd_vel`).

З налаштованим мостом вдалося розробити простий тестовий вузол, що перевіряє правильність прямолінійного руху в наближених до реальних умовах симуляції. Для покращення конвеєра CI/CD була передбачена можливість запуску тестування в прихованому (headless) режимі.
