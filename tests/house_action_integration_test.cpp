#include "main.h"
#include "action.h"
#include "complexitem.h"
#include "copybuffer.h"
#include "editor.h"
#include "gui.h"
#include "house.h"
#include "house_brush.h"
#include "items.h"
#include "live_action.h"
#include "raw_brush.h"
#include "settings.h"

#include <iostream>

namespace {
constexpr uint16_t doorType = 100;
int failures = 0;
std::vector<long> dialogResponses;
unsigned dialogCount = 0;

void check(bool condition, const char* message) {
	if (!condition) {
		std::cerr << "FAIL: " << message << '\n';
		++failures;
	}
}

Door* addDoor(Tile* tile, uint8_t id) {
	Door* door = new Door(doorType);
	door->setDoorID(id);
	tile->items.push_back(door);
	return door;
}

House* addHouse(Map& map, uint32_t id) {
	House* house = new House(map);
	house->setID(id);
	map.houses.addHouse(house);
	return house;
}

Tile* addHouseTile(Map& map, House& house, int x, int y, uint8_t doorId) {
	Tile* tile = map.createTile(x, y, 7);
	house.addTile(tile);
	addDoor(tile, doorId);
	return tile;
}

void testHouseAllocation() {
	Map map;
	House* house = addHouse(map, 1);
	for (unsigned id = 1; id <= 255; ++id) {
		addHouseTile(map, *house, id, 100, static_cast<uint8_t>(id));
	}
	check(house->getEmptyDoorID() == 0, "all 255 occupied IDs report exhaustion");

	Tile* original = map.getTile(255, 100, 7);
	Tile* replacement = original->deepCopy(map);
	delete replacement->items.back();
	replacement->items.pop_back();
	check(house->getEmptyDoorID(replacement) == 255, "replacement releases old mapped tile ID");
	addDoor(replacement, 255);
	check(house->getEmptyDoorID(replacement) == 0, "pending tile IDs remain reserved");
	delete replacement;

	replacement = original->deepCopy(map);
	RAWBrush brush(doorType);
	bool alternate = false;
	brush.draw(&map, replacement, &alternate);
	check(replacement->items.size() == 1 &&
		dynamic_cast<Door*>(replacement->items.front()) &&
		static_cast<Door*>(replacement->items.front())->getDoorID() == 255,
		"RAW replacement reuses the removed door ID in a full house");
	delete replacement;
}

void testMoveHouse() {
	Map map;
	House* destination = addHouse(map, 1);
	House* source = addHouse(map, 2);
	for (unsigned id = 1; id <= 254; ++id) {
		addHouseTile(map, *destination, id, 200, static_cast<uint8_t>(id));
	}
	Tile* original = addHouseTile(map, *source, 300, 200, 255);
	Tile* moved = original->deepCopy(map);
	HouseBrush brush;
	brush.setHouse(destination);
	brush.draw(&map, moved, nullptr);
	Door* door = dynamic_cast<Door*>(moved->items.front());
	check(door && door->getDoorID() == 255, "moving door can reuse free ID 255");
	check(original->getHouseID() == source->getID() &&
		static_cast<Door*>(original->items.front())->getDoorID() == 255,
		"drawing on a pending tile leaves the mapped source unchanged");
	delete moved;

	Map secondMap;
	House* secondDestination = addHouse(secondMap, 3);
	House* secondSource = addHouse(secondMap, 4);
	for (unsigned id = 1; id <= 253; ++id) {
		addHouseTile(secondMap, *secondDestination, id, 210, static_cast<uint8_t>(id));
	}
	Tile* multiDoorOriginal = addHouseTile(secondMap, *secondSource, 300, 210, 255);
	addDoor(multiDoorOriginal, 254);
	Tile* multiDoorMoved = multiDoorOriginal->deepCopy(secondMap);
	brush.setHouse(secondDestination);
	brush.draw(&secondMap, multiDoorMoved, nullptr);
	check(static_cast<Door*>(multiDoorMoved->items[0])->getDoorID() == 255 &&
		static_cast<Door*>(multiDoorMoved->items[1])->getDoorID() == 254,
		"moving multiple doors preserves pending reservations");
	delete multiDoorMoved;
}

void testLiveActionType(Editor& editor) {
	editor.StartLiveServer();
	ActionQueue& queue = *editor.actionQueue;
	BatchAction* batch = queue.createBatch(ACTION_DRAW);
	Action* action = queue.createAction(batch);
	const bool networked = dynamic_cast<NetworkedAction*>(action) != nullptr && action->getType() == ACTION_DRAW;
	check(networked,
		"batch action factory uses the live action subtype");
	if (!networked) {
		delete action;
		delete batch;
		editor.CloseLiveServer();
		return;
	}
	Tile* tile = editor.map.createTile(21, 20, 7);
	addDoor(tile, 1);
	Tile* changed = tile->deepCopy(editor.map);
	static_cast<Door*>(changed->items.front())->setDoorID(2);
	action->addChange(new Change(changed));
	batch->addAndCommitAction(action);
	queue.addBatch(batch);
	queue.undo();
	check(static_cast<Door*>(editor.map.getTile(21, 20, 7)->items.front())->getDoorID() == 1,
		"live batch undo restores the original door ID");
	queue.redo();
	check(static_cast<Door*>(editor.map.getTile(21, 20, 7)->items.front())->getDoorID() == 2,
		"live batch redo restores the changed door ID");
	editor.CloseLiveServer();
}

void testUndoRedoAfterSave(Editor& editor, const wxString& fixtureDirectory) {
	Map& map = editor.map;
	House* house = addHouse(map, 10);
	addHouseTile(map, *house, 19, 20, 1);
	Tile* tile = map.createTile(20, 20, 7);
	house->addTile(tile);
	addDoor(tile, 1);
	map.clearChanges();
	map.setHouseFilename("repair-house.xml");
	map.setSpawnFilename("repair-spawn.xml");
	FileName saveFile(fixtureDirectory + wxFILE_SEP_PATH + "repair.otbm");
	dialogResponses.clear();
	dialogCount = 0;
	editor.saveMap(saveFile, false);
	check(dialogCount == 0, "save repairs duplicate IDs without prompting");
	check(editor.actionQueue->getSize() == 1, "save-time repair creates one undoable action");
	check(saveFile.FileExists() && !map.hasChanged(), "save writes the repaired fixture and clears the changed flag");
	check(static_cast<Door*>(map.getTile(20, 20, 7)->items.front())->getDoorID() == 2,
		"save-time repair assigns an unused door ID");
	editor.actionQueue->undo();
	check(map.hasChanged(), "undo after save marks map changed");
	check(static_cast<Door*>(map.getTile(20, 20, 7)->items.front())->getDoorID() == 1,
		"undo restores the original door ID");
	editor.actionQueue->redo();
	check(static_cast<Door*>(map.getTile(20, 20, 7)->items.front())->getDoorID() == 2,
		"redo restores the repaired door ID");

	addHouseTile(map, *house, 22, 20, 0);
	editor.actionQueue->clear();
	map.clearChanges();
	dialogCount = 0;
	editor.repairHouseDoorIDs(true);
	check(dialogCount == 0 && static_cast<Door*>(map.getTile(22, 20, 7)->items.front())->getDoorID() == 3,
		"global repair silently assigns a missing normal door ID");
	editor.saveMap(saveFile, false);
	check(dialogCount == 0 && !map.hasChanged(), "save clears changes after global repair");
	editor.actionQueue->undo();
	check(map.hasChanged() && static_cast<Door*>(map.getTile(22, 20, 7)->items.front())->getDoorID() == 0,
		"undo after save marks the map changed and restores the missing ID");
	editor.saveMap(saveFile, false);
	check(dialogCount == 0 && !map.hasChanged() && editor.actionQueue->canRedo() &&
		static_cast<Door*>(map.getTile(22, 20, 7)->items.front())->getDoorID() == 0,
		"save preserves redo when the reverted normal door needs no save-time repair");
	editor.actionQueue->redo();
	check(map.hasChanged() && static_cast<Door*>(map.getTile(22, 20, 7)->items.front())->getDoorID() == 3,
		"redo after save marks the map changed and restores the repaired ID");
}

void testGlobalRepair(Editor& editor) {
	Map& map = editor.map;
	House* first = addHouse(map, 11);
	House* second = addHouse(map, 12);
	addHouseTile(map, *first, 30, 30, 1);
	addHouseTile(map, *first, 31, 30, 1);
	addHouseTile(map, *first, 32, 30, 0);
	addHouseTile(map, *second, 33, 30, 5);
	addHouseTile(map, *second, 34, 30, 5);
	addHouseTile(map, *second, 35, 30, 0);
	editor.actionQueue->clear();
	map.clearChanges();

	dialogResponses.clear();
	dialogCount = 0;
	editor.repairHouseDoorIDs(true);
	check(dialogCount == 0 && editor.actionQueue->getSize() == 1 && map.hasChanged() &&
		static_cast<Door*>(map.getTile(31, 30, 7)->items.front())->getDoorID() == 2 &&
		static_cast<Door*>(map.getTile(32, 30, 7)->items.front())->getDoorID() == 3 &&
		static_cast<Door*>(map.getTile(34, 30, 7)->items.front())->getDoorID() == 1 &&
		static_cast<Door*>(map.getTile(35, 30, 7)->items.front())->getDoorID() == 2,
		"global repair fixes duplicate and missing IDs in both houses in one action");
	editor.actionQueue->undo();
	check(static_cast<Door*>(map.getTile(31, 30, 7)->items.front())->getDoorID() == 1 &&
		static_cast<Door*>(map.getTile(35, 30, 7)->items.front())->getDoorID() == 0,
		"one undo restores both houses");
	editor.actionQueue->redo();
	check(static_cast<Door*>(map.getTile(31, 30, 7)->items.front())->getDoorID() == 2 &&
		static_cast<Door*>(map.getTile(35, 30, 7)->items.front())->getDoorID() == 2,
		"one redo reapplies both houses");

	map.clearChanges();
	dialogResponses.clear();
	dialogCount = 0;
	editor.repairHouseDoorIDs(true);
	check(dialogCount == 0 && editor.actionQueue->getSize() == 1 && !map.hasChanged(),
		"global repair does nothing silently when no changes are needed");

	House* full = addHouse(map, 13);
	House* other = addHouse(map, 14);
	for (unsigned id = 1; id <= 255; ++id) {
		addHouseTile(map, *full, id, 300, static_cast<uint8_t>(id));
	}
	addHouseTile(map, *full, 300, 300, 1);
	addHouseTile(map, *other, 301, 300, 0);
	map.clearChanges();
	dialogResponses = {wxID_OK};
	dialogCount = 0;
	editor.repairHouseDoorIDs(true);
	check(dialogCount == 1 && dialogResponses.empty() && editor.actionQueue->getSize() == 1 && !map.hasChanged() &&
		static_cast<Door*>(map.getTile(300, 300, 7)->items.front())->getDoorID() == 1 &&
		static_cast<Door*>(map.getTile(301, 300, 7)->items.front())->getDoorID() == 0,
		"exhausted house prevents partial repairs in every house");
}
}

long rmeTestPopupDialog(const wxString& title, const wxString& text, long style) {
	++dialogCount;
	if (title != "House Door IDs" || !text.Contains("no free Door IDs") || style != wxOK || dialogResponses.empty()) {
		std::cerr << "FAIL: unexpected dialog in headless test\n";
		++failures;
		return wxID_CANCEL;
	}
	const long response = dialogResponses.front();
	dialogResponses.erase(dialogResponses.begin());
	return response;
}

int main() {
	g_settings.setDefaults();
	g_settings.setInteger(Config::AUTO_ASSIGN_DOORID, 1);
	g_settings.setInteger(Config::HOUSE_BRUSH_REMOVE_ITEMS, 0);
	g_settings.setInteger(Config::RAW_LIKE_SIMONE, 1);
	const wxString fixtureDirectory = wxGetCwd() + wxFILE_SEP_PATH + wxString::Format("rme-house-action-fixture-%ld", wxGetProcessId());
	if (wxDirExists(fixtureDirectory) || !wxMkdir(fixtureDirectory)) {
		std::cerr << "FAIL: could not create an isolated fixture directory\n";
		return 1;
	}
	g_settings.setInteger(Config::INDIRECTORY_INSTALLATION, 1);
	g_settings.setString(Config::DATA_DIRECTORY, std::string((fixtureDirectory + wxFILE_SEP_PATH).mb_str(wxConvUTF8)));
	ItemType* type = new ItemType();
	type->id = doorType;
	type->type = ITEM_TYPE_DOOR;
	type->alwaysOnBottom = true;
	type->alwaysOnTopOrder = 2;
	g_items.items.set(doorType, type);

	{
		CopyBuffer buffer;
		Editor editor(buffer, static_cast<LiveClient*>(nullptr));
		testLiveActionType(editor);
		delete editor.actionQueue;
		editor.actionQueue = new ActionQueue(editor);
		testHouseAllocation();
		testMoveHouse();
		testUndoRedoAfterSave(editor, fixtureDirectory);
		testGlobalRepair(editor);
	}
	if (!wxFileName::Rmdir(fixtureDirectory, wxPATH_RMDIR_RECURSIVE)) {
		check(false, "remove isolated fixture directory");
	}
	std::cout << "House/action integration: " << failures << " failures\n";
	return failures ? 1 : 0;
}
