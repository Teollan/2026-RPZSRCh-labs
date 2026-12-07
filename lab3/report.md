<p align="center"><b>МОНУ НТУУ КПІ ім. Ігоря Сікорського ФПСПМ СПіСКС</b></p>

<p align="center">
<b>Звіт з лабораторної роботи 3</b><br/>
"Організація задач робота та інтеграція цифрових контролерів у ROS 2"<br/>
дисципліни "Розробка ПЗ систем реального часу"
</p>

<p align="right"><b>Студент</b>: Козлов Сергій Олександрович група КВ-33</p>
<p align="right"><b>Рік</b>: 2026</p>

## Мета роботи
Опанувати принципи розділення обов'язків при проектуванні логіки робота; порівняти підходи скінченних автоматів (FSM / SMACC2) та дерев поведінки (Behavior Trees, BT.CPP); дослідити вплив часових затримок у контурах керування зі зворотним зв'язком та розробити алгоритм їх динамічної компенсації; освоїти архітектуру ros2_control (ResourceManager, ControllerManager, StateInterface, CommandInterface).

## Виконання Роботи

### 3.1 Проектування логіки сервісного робота прибирання номерів готелю

#### 1. Спроектувати систему керування роботом, який повинен перевіряти наявність подушок/простирадл, очищати ліжко від плям (до 3 спроб), замінювати білизну та ковдри залежно від сезону. Реалізувати завдання двома способами: через скінченний автомат (SMACC2) та через Дерево поведінки (BehaviorTree.CPP).

**Скінченний автомат (SMACC2)**

Автомат `SmMaidRobot` має дві ортогональні області:

- `OrRoom` з клієнтом `ClRoom`: поточний стан номеру;
- `OrCalendar` з клієнтом `ClCalendar`: поточна пора року.

![Діаграма станів SmMaidRobot](maid_robot_fsm_diagram.png)

Усі поведінки синхронні (`SmaccClientBehavior`): дії миттєві, з блокуючою затримкою між станами. Рішення не створювати окремий потік асинхронної поведінки було прийнято свідомо для спрощення автомата. Для реальних тривалих дій SMACC2 забезпечує `SmaccAsyncClientBehavior`.

```bash
ros2 launch lab3_maid_robot maid_robot_fsm.launch.py
```

![Робота скінченного автомата](maid_robot_fsm.png)

**Дерево поведінки (BehaviorTree.CPP)**

Структура дерева описана в `behavior_tree.xml`:

![Структура дерева поведінки](maid_robot_bt_diagram.png)

*На діаграмі опущено декоратори затримки (`<Delay ... />`).*

Поточна пора року зберігається на дошці (blackboard). `IsBlanketInSeason` і `ChangeBlankets` читають її через вхідний порт, а `AdvanceSeason` перезаписує через двонаправлений порт.

```bash
ros2 launch lab3_maid_robot maid_robot_bt.launch.py
```

![Робота дерева поведінки](maid_robot_bt.png)

#### 2. Провести порівняльний аналіз читабельності та модульності обох підходів.

Дерево поведінки читається як план дій зверху вниз, і вся логіка робота описана в одному місці. Листки є незалежними функціями (або класами-нащадками `BT::TreeNode` з єдиним методом `tick()`), незалежними одна від одної і від структури дерева в цілому. Додавання нового кроку (наприклад, «пропилососити підлогу») означає один новий листок і один рядок у XML. Важливо зазначити, що `BehaviorTree.CPP` зчитує структуру дерева під час виконання (runtime). Хоча це і спрощує роботу з бібліотекою та не вимагає додаткової компіляції, втрачається гарантія сумісності — перейменування порту чи зміна типу даних може непомітно порушити роботу програми.

У скінченному автоматі, щоб зрозуміти повний сценарій, необхідно зібрати його з таблиць переходів всіх станів. Крім того, значна частина коду SMACC2 є шаблонною обв'язкою (boilerplate): кожна дія вимагає події, поведінки, стану і рядка в таблиці переходів. Сильна сторона SMACC2 — перевірка переходів компілятором та ортогональні області для незалежних підсистем.

Для лінійного сценарію, як у цьому завданні, дерево поведінки виявилося помітно простішим та гнучкішим. Однак там, де перевірка переходів під час компіляції важливіша за гнучкість, скінченний автомат може бути доцільнішим.

### 3.2 Симуляція пропорційного регулятора та компенсація затримок

Пакет `lab3_servo_controller` побудовано на ros2_control. Вузол `robot_brain` задає цільове положення і передає його регуляторам. Регулятори `PController` та `PdController` контролюють швидкість симульованого сервопривода `ServoActuator` з урахуванням затримок в контурі керування. 

#### 1. Написати вузол, що реалізує пропорційний регулятор приводу суглоба робота: Kp = 5.0, період квантування T = 50 мс, обмеження прискорення та гальмування amax = 0.5 рад/с², цільове переміщення xtarget = 0.05 рад (початковий стан: x = 0, v = 0). Провести розрахунок перехідного процесу при нульових затримках (Δtactuation = 0, Δtfeedback = 0).

`PController` обчислює `U = Kp · (x_target − x_meas)` і записує результат у командний інтерфейс швидкості суглоба. Період T = 50 мс задається частотою циклу `controller_manager` (`update_rate: 20`).

Для розрахунку перехідного процесу використано `servo_sim` та скрипт `plot_servo.py`. Останній запускає сценарії, будує графіки положення та швидкості й обчислює перерегулювання та розмах залишкових коливань.

```bash
ros2 run lab3_servo_controller plot_servo.py servo_plots
```

![Перехідний процес без затримок](servo_plots/1_no_delay.png)

Без затримок привід розганяється з обмеженням прискорення, плавно гальмує і виходить на 0.05 рад приблизно за 1 с без перерегулювання.

#### 2. Додати до симуляції часову затримку активації Δt_actuation = 100 мс та затримку зворотного зв'язку від енкодера Δt_feedback = 50 мс. Отримати графіки положення та швидкості. Проаналізувати перерегулювання та незатухаючі автоколивання навколо цільового положення при різних значеннях Kp, Т та Δtloop.

![Перехідний процес із затримками](servo_plots/2_with_delay.png)

Із затримками той самий регулятор дає перерегулювання 60% (до 0.08 рад) і кілька затухаючих коливань; тривалість перехідного процесу зростає до 3–4 с. Причина: регулятор бачить стан із затримкою 150 мс і починає гальмувати запізно.

![Вплив Kp](servo_plots/4_kp_sweep.png)

![Вплив періоду T](servo_plots/5_period_sweep.png)

![Вплив сумарної затримки](servo_plots/6_loop_delay_sweep.png)

Будь-яка зміна, через яку регулятор реагує пізніше (більший T, більша затримка) або сильніше (більший Kp), збільшує перерегулювання. Після певної межі коливання перестають затухати і наростають з кожним періодом: система втрачає стійкість. При параметрах із завдання (Kp = 5, T = 50 мс, Δt_loop = 150 мс) система ще стійка, коливання затухають.

#### 3. Реалізація лінійного предиктора компенсації затримки: Модифікувати алгоритм регулятора, замінивши поточну помилку на скориговану за виміряною швидкістю (див. формулу з розділу теоретичних відомостей). Здійснити повторне моделювання та оцінити вплив нової формули на поведінку маніпулятора.

`PdController` прогнозує положення на момент, коли команда дійде до двигуна:

```
x_pred = x_meas + v_meas · Δt_loop
U = Kp · (x_target − x_pred)
```

![Компенсація затримки](servo_plots/3_compensation.png)

Предиктор зменшує перерегулювання з 60% до 16%, коливання менші і швидше затухають. Повністю коливання не зникають: лишається пульсація з розмахом близько 0.25 мрад, бо швидкість, за якою робиться прогноз, сама надходить із затримкою 50 мс.

![Неточна оцінка затримки](servo_plots/7_wrong_delay_estimate.png)

Окремо досліджено, що буде, якщо предиктор неточно знає затримку (реальна 150 мс):

Заниження затримки дає лише часткову компенсацію. Завищення дає незатухаючі автоколивання сталої амплітуди: регулятор гальмує зарано, не доходить до цілі, знову розганяється і так без кінця. Перерегулювання в цих випадках формально менше, але привід ніколи не заспокоюється. Отже, точне значення затримки для такої компенсації критичне.

#### 4. Керування життєвим циклом контролерів через ROS 2 CLI: Запустити тестову ноду та за допомогою утиліт ros2 control list_controllers, ros2 control set_controller_state active/inactive відпрацювати сценарій перемикання контролерів у реальному часі.

Склад системи:

- `servo.urdf` описує суглоб `servo_joint` і в тезі `<ros2_control>` підключає апаратний компонент `ServoActuator` з параметрами `a_max` та затримок. Суглоб надає командний інтерфейс `velocity` та інтерфейси стану `position` і `velocity`.
- `controllers.yaml` задає частоту циклу 20 Гц, контролери та їхні параметри (`kp`, `loop_delay`).
- `servo.launch.py` запускає `robot_state_publisher` (він публікує URDF для `controller_manager`), `ros2_control_node`, `joint_state_broadcaster`, активний `p_controller`, неактивний `pd_controller` (`--inactive`) і `robot_brain`.
- `robot_brain` кожні 5 с змінює ціль між 0 та 0.05 рад і публікує її в тему `/servo/target`. Обидва контролери підписані на цю тему, тож вузол не залежить від того, який контролер активний.

Обидва контролери вимагають той самий командний інтерфейс `servo_joint/velocity`, тому активним може бути лише один з них. Під час деактивації контролер записує в команду 0, щоб привід не продовжував рух за останньою командою.

```bash
ros2 launch lab3_servo_controller servo.launch.py
ros2 control list_controllers
ros2 control set_controller_state pd_controller active
ros2 control set_controller_state p_controller inactive
ros2 control set_controller_state pd_controller active
ros2 control list_controllers
ros2 control list_hardware_interfaces
```

![Перемикання контролерів](servo_controllers_switch.png)

Спроба активувати `pd_controller`, поки активний `p_controller`, відхиляється: `controller_manager` повідомляє, що інтерфейс `servo_joint/velocity` вже захоплений іншим контролером. Облік захоплених інтерфейсів веде `ResourceManager` — внутрішня частина `controller_manager`, яка також завантажує апаратний компонент з URDF і видає контролерам доступ до його інтерфейсів. У коді пакета він явно не використовується: з ним працюють через опис інтерфейсів в URDF і в конфігурації контролерів. Після деактивації `p_controller` активація `pd_controller` проходить, і регулятор змінюється без перезапуску системи. Між двома викликами `set_controller_state` активного контролера немає; для атомарного перемикання є `ros2 control switch_controllers --deactivate p_controller --activate pd_controller`.

Під час запуску `controller_manager` також попереджає, що не може ввімкнути планування реального часу (`Could not enable FIFO RT scheduling policy`): у контейнері на стандартному ядрі цикл керування не має гарантованого детермінізму.

<!-- listing
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/season.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/sm_maid_robot.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/orthogonals/or_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/orthogonals/or_calendar.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_enter_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_check_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_replace_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_clean_bed.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_check_blankets.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_change_blankets.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_exit_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/clients/cl_calendar/client_behaviors/cb_advance_season.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_enter_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_check_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_replace_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_clean_bed.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_check_blankets.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_change_blankets.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/fsm/states/st_exit_room.hpp
ros2_ws/src/lab3_maid_robot/src/robot_brain_fsm.cpp
ros2_ws/src/lab3_maid_robot/behavior_tree.xml
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/to_status.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/season_port.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/has_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/has_stains.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/is_blanket_in_season.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/enter_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/replace_bedding.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/clean_stains.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/change_blankets.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/exit_room.hpp
ros2_ws/src/lab3_maid_robot/include/lab3_maid_robot/bt/advance_season.hpp
ros2_ws/src/lab3_maid_robot/src/robot_brain_bt.cpp
ros2_ws/src/lab3_servo_controller/include/lab3_servo_controller/delay_line.hpp
ros2_ws/src/lab3_servo_controller/include/lab3_servo_controller/servo_model.hpp
ros2_ws/src/lab3_servo_controller/src/servo_actuator.cpp
ros2_ws/src/lab3_servo_controller/include/lab3_servo_controller/servo_controller.hpp
ros2_ws/src/lab3_servo_controller/src/p_controller.cpp
ros2_ws/src/lab3_servo_controller/src/pd_controller.cpp
ros2_ws/src/lab3_servo_controller/src/robot_brain.cpp
ros2_ws/src/lab3_servo_controller/src/servo_sim.cpp
ros2_ws/src/lab3_servo_controller/scripts/plot_servo.py
ros2_ws/src/lab3_servo_controller/description/servo.urdf
ros2_ws/src/lab3_servo_controller/config/controllers.yaml
-->

## Висновки

В рамках лабораторної роботи було розглянуто два підходи до організації логіки робота та досліджено вплив затримок у цифровому контурі керування.

Було розроблено логіку сервісного робота прибирання номерів за двома підходами: скінченним автоматом SMACC2 і деревом поведінки BehaviorTree.CPP. Порівняння показало, що для такого сценарію дерево поведінки є більш читабельним та модульним.

Було розроблено модель сервоприводу, інтегровану в `ros2_control` як апаратний компонент, а також П-регулятор і регулятор з лінійним предиктором затримки. Моделювання показало, що затримка контуру в 150 мс перетворює плавний перехідний процес на коливальний з перерегулюванням близько 60%, а збільшення Kp, періоду T чи затримки понад певну межу призводить до втрати стійкості. Предиктор зменшив перерегулювання до 16%, але лише за точного визначення значення затримки. Занижене значення затримки контуру спричиняє менш ефективне регулювання, а завищення призводить до незатухаючих автоколивань.
