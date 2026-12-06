## Automated combat checks. They play the game by themselves, with no window,
## and check that the combat rules still work after every change.
##
## Run them with run_tests.ps1 (Windows) or run_tests.sh (Linux/Mac) in the project folder.
## Each test loads a fresh arena, presses keys like a player would, and checks the result.
extends SceneTree

const MAIN_SCENE := "res://main.tscn"
const ENEMY_WINDUP_FRAMES := 39 # 0.65 s at 60 frames per second (see ENEMY_WINDUP in combat.rs)

var arena: Node
var player
var enemy
var failures: Array[String] = []


func _initialize() -> void:
	_run_all.call_deferred()


func _run_all() -> void:
	var tests := [
		"test_enemy_hits_idle_player",
		"test_light_attack_hurts_enemy",
		"test_heavy_attack_breaks_guard",
		"test_parry_stuns_enemy",
		"test_block_saves_health_but_costs_stamina",
		"test_roll_dodges_attack",
		"test_enemy_can_be_killed",
	]
	for name in tests:
		await _setup()
		var error: String = await call(name)
		_teardown()
		await physics_frame
		if error == "":
			print("  PASS  ", name)
		else:
			print("  FAIL  ", name, ": ", error)
			failures.append(name)
	print("")
	if failures.is_empty():
		print("All %d combat tests passed." % tests.size())
	else:
		print("%d of %d combat tests FAILED: %s" % [failures.size(), tests.size(), ", ".join(failures)])
	quit(1 if failures.size() > 0 else 0)


# ---------- The tests ----------

func test_enemy_hits_idle_player() -> String:
	if not await _wait_until(func(): return player.get_health() < 100.0, 600):
		return "player was never hit in 10 seconds"
	return ""


func test_light_attack_hurts_enemy() -> String:
	enemy.debug_set_passive(true)
	await _get_close_and_lock_on()
	# The enemy blocks some light attacks at random, so allow a few tries.
	for i in 6:
		await _tap("attack_light")
		await _frames(30)
		if enemy.get_health() < 100.0:
			return ""
	return "6 light attacks did no damage"


func test_heavy_attack_breaks_guard() -> String:
	enemy.debug_set_passive(true)
	await _get_close_and_lock_on()
	enemy.debug_force_guard()
	await _tap("attack_heavy")
	await _frames(36) # heavy wind-up is 0.55 s
	if enemy.get_state_name() != "Stunned":
		return "enemy should be Stunned, was " + enemy.get_state_name()
	if enemy.get_health() >= 100.0:
		return "guard break should also do some damage"
	return ""


func test_parry_stuns_enemy() -> String:
	if not await _wait_for_enemy_windup():
		return "enemy never started an attack"
	await _frames(ENEMY_WINDUP_FRAMES - 9) # raise guard ~0.15 s before the hit
	Input.action_press("block")
	await _wait_until(func(): return enemy.get_state_name() != "Windup", 30)
	Input.action_release("block")
	if enemy.get_state_name() != "Stunned":
		return "enemy should be Stunned after a parry, was " + enemy.get_state_name()
	if player.get_health() < 100.0:
		return "a parry should not cost health"
	return ""


func test_block_saves_health_but_costs_stamina() -> String:
	Input.action_press("block") # guard up long before the hit: a block, not a parry
	if not await _wait_for_enemy_windup():
		return "enemy never started an attack"
	await _wait_until(func(): return enemy.get_state_name() != "Windup", 60)
	await _frames(2)
	Input.action_release("block")
	if player.get_health() < 100.0:
		return "blocking should stop the damage"
	if player.get_stamina() >= 100.0:
		return "blocking should cost stamina"
	if enemy.get_state_name() == "Stunned":
		return "an early block should NOT count as a parry"
	return ""


func test_roll_dodges_attack() -> String:
	if not await _wait_for_enemy_windup():
		return "enemy never started an attack"
	await _frames(ENEMY_WINDUP_FRAMES - 9)
	await _tap("roll")
	await _frames(30)
	if player.get_health() < 100.0:
		return "rolling just before the hit should dodge it"
	return ""


func test_enemy_can_be_killed() -> String:
	enemy.debug_set_passive(true)
	await _get_close_and_lock_on()
	for i in 12:
		await _tap("attack_heavy")
		await _frames(65)
		if enemy.get_state_name() == "Dead":
			return ""
	return "enemy still alive after 12 heavy attacks (health %d)" % enemy.get_health()


# ---------- Helpers ----------

func _setup() -> void:
	arena = load(MAIN_SCENE).instantiate()
	root.add_child(arena)
	await _frames(2)
	player = arena.get_node("Player")
	enemy = arena.get_node("Enemy1")
	# Only one enemy, so tests are predictable.
	arena.get_node("Enemy2").free()


func _teardown() -> void:
	for action in ["block", "attack_light", "attack_heavy", "roll", "lock_on"]:
		if InputMap.has_action(action):
			Input.action_release(action)
	arena.free()


func _frames(n: int) -> void:
	for i in n:
		await physics_frame


## Wait until `condition` is true, for at most `max_frames`. Returns true if it happened.
func _wait_until(condition: Callable, max_frames: int) -> bool:
	for i in max_frames:
		if condition.call():
			return true
		await physics_frame
	return condition.call()


## Press a key for one frame, like a quick tap.
func _tap(action: String) -> void:
	Input.action_press(action)
	await _frames(2)
	Input.action_release(action)
	await physics_frame


func _distance() -> float:
	var a: Vector3 = player.global_position
	var b: Vector3 = enemy.global_position
	return Vector2(a.x - b.x, a.z - b.z).length()


func _get_close_and_lock_on() -> void:
	await _wait_until(func(): return _distance() < 2.2, 600)
	await _tap("lock_on")
	await _frames(20) # give the knight time to turn toward the enemy


func _wait_for_enemy_windup() -> bool:
	return await _wait_until(func(): return enemy.get_state_name() == "Windup", 600)
