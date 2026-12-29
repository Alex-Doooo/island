# Island · UE 5.9 · Шаг 1. Передвижение и кувырок

> В Island уже настроен вариант с одним передним монтажом и разворотом. Повторный перенос поверх изменённых Blueprint перезапишет настройки.

Источник — `C:\Users\FFpc\RiderProjects\GameAnimationSample`. Цель — `C:\Users\FFpc\RiderProjects\Island`. В этой поставке аналог старого `CBP_SandboxCharacter` называется `/Game/Blueprints/SandboxCharacter_CMC`. Его Anim Blueprint — `SandboxCharacter_CMC_ABP`. Вариант `SandboxCharacter_Mover` для этого шага не нужен. По условиям шага исключаем паркур.

## 1. Зависимости

Это профиль для **предварительно очищенной** копии CMC с камерой GASP, сохранёнными узлами ABP и запрошенной Animation Locomotion Library. Добавь объекты в существующий массив `Plugins` в `Island.uproject`, сохранив запись редактора. Ниже показан отдельный массив для удобства чтения.

```json
[
  { "Name": "PoseSearch", "Enabled": true },
  { "Name": "AnimationLocomotionLibrary", "Enabled": true },
  { "Name": "CurveExpression", "Enabled": true },
  { "Name": "DrawDebugLibrary", "Enabled": true },
  { "Name": "MovieSceneAnimMixer", "Enabled": true },
  { "Name": "Mover", "Enabled": true }
]
```

- В установленном UE 5.9 файл `Engine/Plugins/.../PoseSearch.uplugin` уже включает `Chooser`, `AnimationWarping`, `BlendStack`, `MotionWarping` и `RigVM`. В этой сборке `EnhancedInput` и `GameplayCameras` включены по умолчанию. Если в проекте они отключены явно, включи их. При прямой зависимости модуля Island от MotionWarping можно также явно объявить плагин в проекте.
- В `SandboxCharacter_CMC_ABP` обнаружены ссылки на `CurveExpression`, `DrawDebugLibrary`, `MovieSceneAnimMixer` и `Mover` (включая `MoverTrajectoryPredictor`). Подключение Mover не меняет компонент движения Pawn. Убирай эти плагины только после удаления всех соответствующих узлов, переменных и типов и повторной проверки. AnimationLocomotionLibrary оставлена по заданию. В проверенных ссылках CMC её runtime-модуль не обнаружен.
- Если переносишь персонажа до очистки, этот список недостаточен. В частности, `AC_SmartObjectAnimation` тянет GameplayInteractions и SmartObjects, а визуальные варианты могут потребовать LiveLink, RigLogic и HairStrands. Очищай копию исходного проекта с его родными плагинами.
- `AIModule` и `GameplayTags` — модули движка. Не добавляй их в Plugins. Для Blueprint-переноса дополнительных зависимостей C++ нет. В текущем `Source/Island/Island.Build.cs` два вызова PublicDependencyModuleNames повторяют первые пять имён. При переходе на минимальный вариант для шаблона и будущих вызовов AI, тегов и Motion Warping замени оба блока следующим кодом.

```csharp
PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
PrivateDependencyModuleNames.AddRange(new[] {
    "InputCore", "EnhancedInput", "AIModule", "GameplayTags", "MotionWarping"
});
```

Для текущего пустого игрового модуля вторая строка зависимостей служит заделом. Если код напрямую использует API анимационных плагинов, добавляй по мере использования `PoseSearch`, `Chooser`, `AnimationWarpingRuntime`, `AnimationLocomotionLibraryRuntime`, `BlendStack`. Два суффикса Runtime обязательны в именах этих модулей. Для собственных задач GameplayTasks и навигационных запросов оставь соответственно `GameplayTasks` и `NavigationSystem`. Зависимости, типы которых нужны публичным заголовкам, перенеси в Public. Editor-модули в Island не добавляй.

После правок закрой редактор, обнови файлы проекта и собери IslandEditor Development Win64. Статический поиск имён в пакетах не доказывает абсолютный минимум. Проверка — чистый запуск редактора, компиляция ассетов и пробный cook карты без ошибок загрузки модулей.

## 2. Очистка и миграция

1. Сохрани текущие изменения Island. Создай отдельную рабочую копию GASP с его .uproject, Config и Content. Открой её в UE 5.9 и проверь исходное движение CMC. Копии одного Pawn внутри исходного проекта недостаточно, поскольку таблицы и интерфейсы общие.
2. Открой `Blueprints/SandboxCharacter_CMC`. Проверь родителя Character, компонент CharacterMovement, `SKM_UEFN_Mannequin`, скелет `SK_UEFN_Mannequin`, Anim Class `SandboxCharacter_CMC_ABP`. Сохрани `AC_PreCMCTick`, обновление траектории, `SetupCamera`, интерфейсы обмена с ABP и нужные кривые. Сохрани Motion Warping для будущих атак.
3. Начни с входа `IA_Jump`. Убери вызов `TryTraversalAction` и развилки по `TraversalCheckFailed` и `MontageSelectionFailed`. На Started при разрешённом прыжке и отсутствии кувырка вызывай `Jump`. На Completed и Canceled вызывай `StopJumping`. Проверь `CanPerformJumpAction` на ссылки к удаляемому компоненту. Оставь стандартный Can Jump и Jump Max Count = 1. У препятствия должен выполняться тот же обычный прыжок.
4. Через Find References проверь `AC_TraversalLogic`, `GetTraversalCheckInputs`, `Get_PropertiesForTraversal`, делегаты, таймеры, Tick, изменения Movement Mode и Warp Targets. Отсоедини вызовы, убери связанные с паркуром трассировки, переключения в Flying и компонент. Не удаляй общие члены BPI, пока есть потребители. Если интерфейс требует функцию, временно верни нейтральное значение без трассировок. Для полной очистки измени контракт и всех потребителей в рабочей копии.
5. Отключи демо-переключение персонажей, визуальные замены, Smart Objects, взаимодействия, ragdoll и экспериментальные режимы, которые подключены к вводу. Удали вызовы и зависимости `AC_VisualOverrideManager` и `AC_SmartObjectAnimation`, сохрани активный меш и камеру. Удали ссылки на виджеты и демо-контроллеры. Проверь Cast и чтение настроек из GameMode/PlayerController образца. Предусмотри локальные значения по умолчанию.
6. В `SandboxCharacter_CMC_ABP` сохрани Motion Matching, Pose History, расчёт траектории, позы прыжка, падения и приземления. Проверь `FromTraversal`, `MovingTraversal`, таблицу `CHT_PoseSearchDatabases` и экспериментальную `CHT_CMCCharacterAnimations`. Удали ветки и строки выбора для паркура, включая ссылки на `PSD_Traversal`, базы `*_FromTraversal` и записи препятствий в `PSD_SM_CMC_Transitions`, если они достижимы. Если экспериментальная машина состояний не нужна, убери её ветку и ссылки целиком. Проверь обычные fallback-строки. Пересобери изменённые базы Pose Search. Не удаляй ассеты принудительно.
7. В `/Game/Input/IMC_Sandbox` оставь `IA_Move`, `IA_Look`, при необходимости `IA_Look_Gamepad`, `IA_Sprint`, `IA_Strafe`, `IA_Crouch`, `IA_Jump`. Удали привязки `IA_Traverse`, `IA_Walk`, `IA_Aim` и демо-действий. Проверь, что обычный темп — Run, спринт переключает Gait, стрейф меняет Rotation Mode, а Can Crouch включён. Сохрани исходные модификаторы осей. В Pawn уже есть AddMappingContext. Регистрируй контекст один раз после получения локального контроллера. В Island уже настроены EnhancedPlayerInput и EnhancedInputComponent.
8. Скомпилируй и сохрани изменённые ассеты. В Reference Viewer проверь также мягкие ссылки и цепочки через Chooser, базы поз, звуки, камеру и интерфейсы. В Content Browser выбери CMC, его ABP, IMC и нужные клипы кувырка. Выполни **Asset Actions → Migrate**. Если Asset Report включает демо-карты, персонажа Mover или папку Traversal, вернись к источнику ссылки. Простое снятие галочек может оставить битые ссылки. Укажи именно `C:\Users\FFpc\RiderProjects\Island\Content`. [Руководство Epic по миграции](https://dev.epicgames.com/documentation/en-us/unreal-engine/migrating-assets-in-unreal-engine).
9. Не переноси Config целиком, секцию CollisionProfile и пользовательские каналы паркура. Проверь в перенесённых узлах параметры Trace Channel и профили капсулы. Используй штатный Pawn для капсулы, стандартные каналы по назначению для камеры и проверок окружения. Через Project Settings → Gameplay Tags добавь только используемые теги из `Config/DefaultGameplayTags.ini` образца, включая нужные Foley. Проверь Output Log на Missing Script, Invalid Gameplay Tag и Accessed None.
10. В Island создай `BP_IslandGameMode` от GameModeBase. В Class Defaults назначь Default Pawn Class = SandboxCharacter_CMC (или его проектный дочерний BP). В Project Settings → Maps & Modes установи Default GameMode = BP_IslandGameMode. На тестовой карте проверь World Settings → GameMode Override = None либо тот же режим. Поставь PlayerStart над полом. Убери второй Pawn с Auto Possess Player 0. Запусти Play, проверь движение и камеру до добавления кувырка.

## 3. Dodge Roll

### Клип и граф

1. В `/Game/Characters/UEFN_Mannequin/Animations/Jump` есть `M_Neutral_Jump_F_Land_Roll_Lfoot` и `M_Neutral_Jump_F_Land_Roll_Rfoot`. Это приземления с перекатом. Суффикс описывает опорную ногу. Сделай дубликат, обрежь воздушный вход и проверь переход из стойки. Не меняй исходные клипы в базе прыжков. Подкат Slide имеет другую позу и может требовать склейки Into, Loop и Out.
2. Для Mixamo выбери вариант с поступательным движением, отключи In Place. Перенеси через IK Retargeter на `SK_UEFN_Mannequin`. Если иерархия начинается с Hips, подготовь отдельную корневую кость и запеки в неё горизонтальную траекторию, компенсировав движение таза. Сохрани переворот корпуса в позе. Проверь трек root на целевом клипе. Один флаг Root Motion не создаёт смещения.
3. На дубликате Anim Sequence включи **Enable Root Motion**, для A_Dodge установи Root Motion Root Lock = Zero. В этом клипе первый кадр приходится на падение, поэтому Anim First Frame смещает модель далеко от капсулы. В превью проверь реальную дистанцию и направление root, отсутствие бокового сноса и скачка в конце. В Class Defaults ABP выставь **Root Motion from Montages Only** и проверь обычное передвижение. На земле оставь CMC в Walking. Не добавляй LaunchCharacter или SetActorLocation поверх root motion. [Root Motion в UE 5.9](https://dev.epicgames.com/documentation/en-us/unreal-engine/root-motion-in-unreal-engine).
4. В Anim Slot Manager скелета создай `DefaultGroup.FullBody` и сохрани скелет. Создай монтажи `AM_Dodge_F/B/L/R` со слотом FullBody. В ABP поставь Slot FullBody после итогового смешивания поз перед Output Pose. Оставь вычисление Pose History и траектории активным. На Slot включи **Always Update Source Pose**. Если заменяешь существующий DefaultSlot, обнови и его потребителей. В CMC и ABP есть проверки DefaultSlot и IsSlotActive. Проверь также Blueprint_GetSlotMontageLocalWeight. Кувырок не должен запускать выход FromTraversal. [Слоты и обновление исходной позы](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-slots-in-unreal-engine).

### Ввод и направление

Создай цифровой `IA_Dodge` в IMC_Sandbox и обрабатывай Started. Игрок передаёт желаемое направление в `AC_CombatComponent.TryDodge(WorldDirection)` через владельца. ИИ сможет передать свой мировой вектор в ту же функцию. Сохраняй вектор движения после преобразования относительно камеры, до AddMovementInput. На Completed/Canceled сбрасывай его. Не преобразовывай мировой ввод второй раз.

```text
World = Forward(CameraYaw) * Move.Y + Right(CameraYaw) * Move.X
Dir = Normalize2D(World) при длине > 0.15, иначе ActorForward
F = Dot(Dir, ActorForward)
R = Dot(Dir, ActorRight)
если abs(F) >= abs(R) → F >= 0 ? AM_Dodge_F : AM_Dodge_B
иначе                 → R >= 0 ? AM_Dodge_R : AM_Dodge_L
```

Для четырёх клипов проверь направление **смещения root** относительно персонажа. Зафиксируй yaw на старте и приостанови автоповорот, включая `UpdateRotation_PreCMC`. Камера может вращаться свободно. Если есть только один передний клип, выбери одну из четырёх мировых осей ±ActorForward, ±ActorRight, один раз разверни капсулу по ней и сыграй передний монтаж. Этот вариант меняет направление взгляда. Для стрейфа с сохранением взгляда нужны соответствующие боковые и задний клипы. Одновременный разворот и направленное смещение дадут ошибку направления.

### Начало, защита и выход

1. Проверь Is Moving on Ground, отсутствие активной атаки, оглушения, смерти и повторного кувырка. Для первого варианта разрешай старт стоя. Сохрани настройки поворота, установи `bIsDodging`, запрети новые атаки, прыжок, смену стойки и обычный AddMovementInput. Не вызывай Disable Movement или Disable Input. Продолжай считывать оси и обновлять траекторию.
2. Запусти **Play Montage** на активном Mesh. При отказе запуска сразу выполни очистку. Начальные значения Blend In 0,08 с и Blend Out 0,15 с подстрой по клипу и фактическому смещению капсулы.
3. Создай Blueprint `ANS_Invulnerability` от AnimNotifyState. Поставь на монтаж в интервале переката, например от 20% до 65% длительности. Для клипа 0,8 с это 0,16–0,52 с. Это исходные параметры настройки. В Received Notify Begin/End через MeshComp → Get Owner → BPI_CombatInterface включай и снимай защиту текущего кувырка в AC_CombatComponent. Не храни владельца или состояние в общем объекте Notify. [Anim Notify State](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-notifies-in-unreal-engine).
4. В единой точке приёма урона до списания HP и запуска hit reaction проверяй `bDodgeInvulnerable`. При активной защите отклоняй попадание. Все пути, включая снаряды, должны проходить эту проверку. Не отключай коллизии капсулы. В сетевой игре решение принимает сервер, который должен исполнять монтаж и получать notify.
5. На Blend Out сними защиту. На Completed, Interrupted, ошибке запуска и принудительной отмене вызывай общую идемпотентную `FinishDodge` для текущего запуска. Очисти только защиту кувырка, сбрось `bIsDodging`, восстанови прежние настройки поворота и разреши обычный ввод с учётом других блокировок. Не позволяй старому callback сбросить новый кувырок. Не перезапускай Anim Instance. Когда вес FullBody падает до нуля, видна актуальная поза Motion Matching.

## Приёмка в PIE и Standalone

- Проверь бег, спринт, стрейф, приседание, прыжок на месте, с разбега и у низкой стены. Нет захвата уступа, перелезания и ошибок в логе.
- Проверь четыре направления, диагонали, отсутствие ввода и камеру, повёрнутую на 90°. Включи `show collision`. Капсула следует за персонажем, стена блокирует движение, в конце нет отката меша.
- Нанеси тестовый урон до окна, внутри и после. HP меняется только до и после. Прерви монтаж внутри окна, повтори урон и убедись, что защита снята. Проверь двух персонажей одновременно.
- Удерживай движение через конец монтажа и меняй направление во время переката. Проверь возврат к бегу и стрейфу без T-позы, зависания и повторного старта от удержания кнопки.
