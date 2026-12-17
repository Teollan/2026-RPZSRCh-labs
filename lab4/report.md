<p align="center"><b>МОНУ НТУУ КПІ ім. Ігоря Сікорського ФПСПМ СПіСКС</b></p>

<p align="center">
<b>Звіт з лабораторної роботи 4</b><br/>
"Модульне тестування C++ програм та вузлів ROS 2 (GTest, GMock)"<br/>
дисципліни "Розробка ПЗ систем реального часу"
</p>

<p align="right"><b>Студент</b>: Козлов Сергій Олександрович група КВ-33</p>
<p align="right"><b>Рік</b>: 2026</p>

## Мета роботи
Опанувати методологію модульного тестування C++ коду та вузлів ROS 2 за допомогою GoogleTest та GoogleMock; навчитися проєктувати ізольовані тестові фікстури, створювати мок-об'єкти та перевіряти взаємодію через них, тестувати аварійне завершення програми (death tests), перевіряти вузли в ізоляції за допомогою rtest та автоматизувати запуск тестів через `colcon test`.

## Виконання Роботи

### 4.1 Модульні тести GTest для C++

#### Створити клас математичного фільтра даних (на приклад, фільтр низьких частот для залишкових автоколивань маніпулятора після П-регулятора з ЛР№3) з застосуванням rclcpp::Node. Написати базові тести TEST() та фікстуру TEST_F(), яка у SetUp() викликає rclcpp::init(), створює екземпляр вузла та тестового підписника/видавця, а в TearDown() виконує rclcpp::shutdown(). Перевірити публікацію теми вузлом для перевірки звичайних режимів. Додати аварійні тести EXPECT_DEATH() для перевірки надходження критичних ексепшнів чи assert() при передачі порожнього або NaN масиву.

**Фільтр**

`LowPassFilterNode` реалізує фільтр низьких частот першого порядку.

Математична модель:
```
y[n] = y[n−1] + α · (x[n] − y[n−1])
α = dt / (τ + dt),  τ = 1 / (2π · fc)
```

Частота дискретизації fs = 20 Гц.
Частота зрізу fc = 1 Гц.

**Базові тести TEST() (приклад)**

```cpp
TEST(LowPassFilterCoefficient, MatchesFirstOrderDiscretisation) {
  double omega = 2.0 * std::numbers::pi * LowPassFilterNode::Fc;

  EXPECT_NEAR(alpha, (omega * dt) / (1.0 + (omega * dt)), 1e-12);
}
```

**Метод SetUp() фікстури LowPassFilterNodeTest**

```cpp
void SetUp() override {
  rclcpp::init(0, nullptr);

  filterNode = std::make_shared<LowPassFilterNode>();
  helperNode = std::make_shared<rclcpp::Node>("test_helper");

  rawPublisher = helperNode->create_publisher<Signal>("signal/raw", 10);
  filteredSubscription = helperNode->create_subscription<Signal>(
    "signal/filtered", 10,
    [this](const Signal& message) { received.push_back(message); }
  );

  executor = std::make_unique<rclcpp::executors::SingleThreadedExecutor>();
  executor->add_node(filterNode);
  executor->add_node(helperNode);

  ASSERT_TRUE(spin([this]() {
    return rawPublisher->get_subscription_count() > 0 &&
      filteredSubscription->get_publisher_count() > 0;
  })) << "helper node never discovered the filter node";
}
```

**Тести TEST_F фікстури LowPassFilterNodeTest (приклад)**

```cpp
TEST_F(LowPassFilterNodeTest, FirstSamplePrimesState) {
  EXPECT_FALSE(filterNode->isPrimed());

  EXPECT_DOUBLE_EQ(filterNode->step(5.0), 5.0);
  EXPECT_TRUE(filterNode->isPrimed());
}
```

**Фікстура LowPassFilterDeathTest**
```cpp
class LowPassFilterDeathTest : public LowPassFilterNodeTest
{
protected:
  void SetUp() override {
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    LowPassFilterNodeTest::SetUp();
  }
};
```

**Аварійні тести EXPECT_DEATH()**

```cpp
TEST_F(LowPassFilterDeathTest, NodeAbortsOnNanMessage) {
  EXPECT_DEATH({
    publish({0.5, NaN});
    spin([]() { return false; });
  }, "NaN sample");
}
```

```bash
./build/lab4/low_pass_filter_node_test
```

![Тести фільтра низьких частот](low_pass_filter_tests.png)

### 4.2 Створення абстрактного Mock-об'єкта та мок-тести вузлів через rtest

#### 4.2.1 Напишіть клас MockHardwareLogger застосовуючи макрос MOCK_METHOD, для верифікації вузол коректно взаємодіє з обладнанням нижче рівня ROS2 без використання АЗ.

**Інтерфейс HardwareLogger**

Оскільки `MOCK_METHOD(..., (override))` призначений для роботи з віртуальними методами, визначимо абстрактний клас.

```cpp
class HardwareLogger {
public:
  virtual ~HardwareLogger() = default;

  virtual void logCriticalFault(const std::string& reason, float voltage) = 0;
  virtual void setStatusLed(int colorCode) = 0;
};
```

**Мок MockHardwareLogger**

```cpp
class MockHardwareLogger : public HardwareLogger {
public:
  MOCK_METHOD(void, logCriticalFault, (const std::string& reason, float voltage), (override));
  MOCK_METHOD(void, setStatusLed, (int colorCode), (override));
};
```

**Вузол моніторингу батареї**

`BatteryMonitorNode` контролює стан батареї через сенсор. Нормальною напругою вважається ~12 В. Якщо сенсор зчитує напругу нижче 10.5 В або певний час не публікує дані — монітор переходить в аварійний стан. Аварійні стани вимагають ручного скидання через сервіс `/reset_fault`.

#### 4.2.2 Детерміноване тестування вузлів ROS2 через rtest. Реалізуйте такі 4 тестові сценарії: штатний режим роботи; спрацювання захисту при низькій напрузі; тайм-аут сторожового таймера (Watchdog); взаємодія через сервіс /reset_fault.

**Метод SetUp() фікстури BatteryMonitorNodeTest**

```cpp
void SetUp() override {
  rclcpp::init(0, nullptr);

  hardware = std::make_shared<StrictMock<MockHardwareLogger>>();
  node = std::make_shared<BatteryMonitorNode>(hardware);

  voltageSubscription = rtest::findSubscription<Voltage>(node, "/battery_voltage");
  ASSERT_TRUE(voltageSubscription);

  emergencyStop = rtest::findPublisher<EmergencyStop>(node, "/emergency_stop");
  ASSERT_TRUE(emergencyStop);

  resetFault = rtest::findService<ResetFault>(node, "/reset_fault");
  ASSERT_TRUE(resetFault);

  std::vector<std::shared_ptr<rclcpp::TimerBase>> timers = rtest::findTimers(node);
  ASSERT_EQ(timers.size(), 1u);
  watchdog = timers[0];
}
```

**Тести фікстури BatteryMonitorNodeTest (приклад)**

```cpp
TEST_F(BatteryMonitorNodeTest, WatchdogDetectsMissingSensor) {
  EXPECT_CALL(*emergencyStop, publish(_)).Times(0);
  tickWatchdog(BatteryMonitorNode::sensorTimeoutTicks - 1);
  Mock::VerifyAndClearExpectations(emergencyStop.get());

  EXPECT_CALL(*hardware, logCriticalFault("SENSOR_TIMEOUT", FloatEq(0.0f))).Times(1);
  EXPECT_CALL(*hardware, setStatusLed(LedColor::red));
  EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, true))).Times(1);

  tickWatchdog(1);
}
```

```bash
./build/lab4/battery_monitor_node_test
```

![Тести монітора батареї](battery_monitor_tests.png)

### 4.3 Налаштування CMakeLists.txt та CI/CD запуску

#### Оформити тестові цілі у CMakeLists.txt за допомогою ament_add_gtest та ament_add_gmock. Виконати автоматичний запуск через colcon test --packages-select <package_name> --event-handlers console_direct+.

```cmake
ament_add_ros_isolated_gtest(low_pass_filter_node_test
  test/low_pass_filter_node.test.cpp src/low_pass_filter_node.cpp)
target_include_directories(low_pass_filter_node_test PRIVATE include)
target_link_libraries(low_pass_filter_node_test ${low_pass_filter_DEPS})
target_compile_options(low_pass_filter_node_test PRIVATE -UNDEBUG)

add_executable(battery_monitor_node_test
  test/battery_monitor_node.test.cpp src/battery_monitor_node.cpp)
target_include_directories(battery_monitor_node_test PRIVATE include)
target_link_libraries(battery_monitor_node_test
  ${battery_monitor_DEPS}
  rtest::publisher_mock
  rtest::subscription_mock
  rtest::service_mock
  rtest::timer_mock
  GTest::gmock_main
)
ament_add_gmock_test(battery_monitor_node_test
  RUNNER "${ament_cmake_ros_DIR}/run_test_isolated.py")
```


```bash
colcon build
colcon test --packages-select lab4 --event-handlers console_direct+
colcon test-result --all
```

![Запуск colcon test](colcon_test.png)

<!-- listing
ros2_ws/src/lab4/include/lab4/low_pass_filter_node.hpp
ros2_ws/src/lab4/src/low_pass_filter_node.cpp
ros2_ws/src/lab4/include/lab4/hardware_logger.hpp
ros2_ws/src/lab4/include/lab4/console_hardware_logger.hpp
ros2_ws/src/lab4/include/lab4/battery_monitor_node.hpp
ros2_ws/src/lab4/src/battery_monitor_node.cpp
ros2_ws/src/lab4/test/low_pass_filter_node.test.cpp
ros2_ws/src/lab4/test/mock_hardware_logger.hpp
ros2_ws/src/lab4/test/battery_monitor_node.test.cpp
ros2_ws/src/lab4/launch/lab4.launch.py
ros2_ws/src/lab4/CMakeLists.txt
ros2_ws/src/lab4/package.xml
-->

## Висновки

В рамках лабораторної роботи було розроблено два вузли і покрито їх модульними тестами з використанням GoogleTest, GoogleMock та rtest.

Для фільтра низьких частот було написано базові тести `TEST()`, тести з фікстурою `TEST_F()`, яка створює контекст ROS, вузол і допоміжні видавця та підписника, а також аварійні тести `EXPECT_DEATH()`.

Для монітора батареї залежність від обладнання було винесено в інтерфейс, що дозволило замінити її моком `MockHardwareLogger` і перевіряти взаємодію вузла з обладнанням через `EXPECT_CALL`. rtest дав змогу викликати callback-и підписки, таймера та сервісу напряму і перехоплювати публікації, тому всі сценарії, включно з тайм-аутом сторожового таймера, перевіряються детерміновано, без DDS і без очікування в реальному часі.

Тести було додано до пайплайну CI/CD і запускаються через `colcon test`.
