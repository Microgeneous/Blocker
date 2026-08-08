#include "BlockManager.hpp"
#include "Enums.hpp"

BlockManager* BlockManager::get() {
	static BlockManager instance;
	return &instance;
}

void BlockManager::removeUser(BlockType type, unsigned int accountID) {
	getUsers(type).erase(accountID);
}

void BlockManager::addUser(BlockType type, unsigned int accountID, ZStringView username) {
	getUsers(type)[accountID] = username;
}

bool BlockManager::isBlocked(BlockType type, unsigned int accountID) {
	return getUsers(type).find(accountID) != getUsers(type).end();
}

void BlockManager::loadUsers() {
	auto& container = Mod::get()->getSaveContainer();
	for (const auto& [k, v] : container) {
		auto accountIDRes = numFromString<unsigned int>(k);
		if (!accountIDRes || m_blockedUsers.contains(accountIDRes.unwrap())) continue;
		for (const auto& [k1, v1] : v) {
			auto typeIDRes = numFromString<unsigned int>(k1);
			if (!typeIDRes) continue;
			for (const auto& [k2, v2] : v1) {
				auto blockedIDRes = numFromString<unsigned int>(k2);
				if (!blockedIDRes) continue;
				m_blockedUsers[accountIDRes.unwrap()][static_cast<BlockType>(typeIDRes.unwrap())][blockedIDRes.unwrap()] = v2.asString().unwrapOrDefault();
			}
		}
	}
}

void BlockManager::saveUsers() {
	auto& container = Mod::get()->getSaveContainer();
	for (const auto& [k, v] : m_blockedUsers) {
		for (const auto& [k1, v1] : v) {
			if (k1 == BlockType::Profiles) continue;
			for (const auto& [k2, v2] : v1) {
				container[numToString(k)][numToString(static_cast<unsigned int>(k1))][numToString(k2)] = v2;
			}
		}
	}
}

void BlockManager::recoverFromPredecessor() {
	if (Mod::get()->getSavedValue<bool>("migrated-from-predecessor")) return;
	auto res = file::readJson(dirs::getModsSaveDir() / "alphalaneous.blocker" / "saved.json");
	if (!res) return;
	Mod::get()->setSavedValue("migrated-from-predecessor", true);
	for (const auto& [k, v] : std::move(res).unwrap()) {
		auto accountIDRes = numFromString<unsigned int>(k);
		if (!accountIDRes || m_blockedUsers.contains(accountIDRes.unwrap())) continue;
		for (const auto& [k1, v1] : v) {
			auto typeIDRes = numFromString<unsigned int>(k1);
			if (!typeIDRes) continue;
			for (const auto& [k2, v2] : v1) {
				auto blockedIDRes = numFromString<unsigned int>(k2);
				if (!blockedIDRes) continue;
				m_blockedUsers[accountIDRes.unwrap()][static_cast<BlockType>(typeIDRes.unwrap())][blockedIDRes.unwrap()] = v2.asString().unwrapOrDefault();
			}
		}
	}
	BlockManager::get()->saveUsers();
}

void BlockManager::importFromRevisedLevelCells() {
	// if (Mod::get()->getSavedValue<bool>("migrated-from-revisedlevelcells")) return Notification::create("Already imported users from RLC!", NotificationIcon::Info, 2.5f)->show();
	auto res = file::readString(dirs::getModConfigDir() / "raydeeux.revisedlevelcells" / "ignoredUsers.txt");
	if (!res) return Notification::create("Could not import users from RLC!", NotificationIcon::Info, 2.5f)->show();
	// Mod::get()->setSavedValue("migrated-from-revisedlevelcells", true);
	for (const auto& substr : geode::utils::string::split(std::move(res).unwrap(), "\n")) {
		auto trimmedSubstr = geode::utils::string::trim(substr);
		if (geode::utils::string::startsWith(trimmedSubstr, "#")) continue;
		if (trimmedSubstr.empty() || trimmedSubstr[0] < '1' || trimmedSubstr[0] > '9') continue;
		if (!geode::utils::string::contains(trimmedSubstr, "# [RLC] Username: ")) continue;
		if (!geode::utils::string::endsWith(trimmedSubstr, " [RLC] #")) continue;
		auto splitIgnoredUser = geode::utils::string::split(trimmedSubstr, " ");
		if (splitIgnoredUser.size() != 7) continue;
		auto resInt = geode::utils::numFromString<int>(splitIgnoredUser.at(0));
		if (!resInt) continue;
		auto& blockedUsersOfCurrentAccountForLevels = m_blockedUsers[GJAccountManager::get()->m_accountID][static_cast<BlockType>(BlockType::Levels)];
		if (blockedUsersOfCurrentAccountForLevels.contains(resInt.unwrap())) continue;
		blockedUsersOfCurrentAccountForLevels[resInt.unwrap()] = splitIgnoredUser.at(4);
	}
	BlockManager::get()->saveUsers();
	Notification::create("Imported users from RLC!", NotificationIcon::Success, 2.5f)->show();
}

void BlockManager::importFromVariousCommentTweaks() {
	// if (Mod::get()->getSavedValue<bool>("migrated-from-variouscommenttweaks")) return Notification::create("Already imported users from VCT!", NotificationIcon::Info, 2.5f)->show();
	auto res = file::readString(dirs::getModConfigDir() / "raydeeux.variouscommenttweaks" / "ignoredUsers.txt");
	if (!res) return Notification::create("Could not import users from VCT!", NotificationIcon::Error, 2.5f)->show();
	// Mod::get()->setSavedValue("migrated-from-variouscommenttweaks", true);
	for (const auto& substr : geode::utils::string::split(std::move(res).unwrap(), "\n")) {
		auto trimmedSubstr = geode::utils::string::trim(substr);
		if (geode::utils::string::startsWith(trimmedSubstr, "#")) continue;
		if (trimmedSubstr.empty() || trimmedSubstr[0] < '1' || trimmedSubstr[0] > '9') continue;
		if (!geode::utils::string::contains(trimmedSubstr, "# [VCT] Username: ")) continue;
		if (!geode::utils::string::endsWith(trimmedSubstr, " [VCT] #")) continue;
		auto splitIgnoredUser = geode::utils::string::split(trimmedSubstr, " ");
		if (splitIgnoredUser.size() != 7) continue;
		auto resInt = geode::utils::numFromString<int>(splitIgnoredUser.at(0));
		if (!resInt) continue;
		auto& blockedUsersOfCurrentAccountForComments = m_blockedUsers[GJAccountManager::get()->m_accountID][static_cast<BlockType>(BlockType::Comments)];
		if (blockedUsersOfCurrentAccountForComments.contains(resInt.unwrap())) continue;
		blockedUsersOfCurrentAccountForComments[resInt.unwrap()] = splitIgnoredUser.at(4);
	}
	BlockManager::get()->saveUsers();
	Notification::create("Imported users from VCT!", NotificationIcon::Success, 2.5f)->show();
}

std::unordered_map<unsigned int, std::string>& BlockManager::getUsers(BlockType type) {
	return m_blockedUsers[GJAccountManager::get()->m_accountID][type];
}

$on_game(ModsLoaded) {
	BlockManager::get()->recoverFromPredecessor();
}

$on_mod(DataLoaded) {
	BlockManager::get()->loadUsers();
}

$on_mod(DataSaved) {
	BlockManager::get()->saveUsers();
}

class BlockGrabber : public UserListDelegate {
public:

	static BlockGrabber* s_instance;

	BlockGrabber() {
		GameLevelManager::get()->m_userListDelegate = this;
		GameLevelManager::get()->invalidateUserList(UserListType::Blocked, true);
		GameLevelManager::get()->getUserList(UserListType::Blocked);
	}

	static BlockGrabber* start() {
		if (!s_instance) {
			s_instance = new BlockGrabber();
		}
		return s_instance;
	}

	void finish() {
		GameLevelManager::get()->m_userListDelegate = nullptr;
		delete s_instance;
		s_instance = nullptr;
	}

	void getUserListFinished(cocos2d::CCArray* scores, UserListType type) {
		auto& users = BlockManager::get()->getUsers(BlockType::Profiles);
		for (auto& user : scores->asExt<GJUserScore>()) {
			users[user->m_accountID] = user->m_userName;
		}
		finish();
	}

	void getUserListFailed(UserListType type, GJErrorCode errorType) {
		finish();
	}

	void userListChanged(cocos2d::CCArray* scores, UserListType type) {}
	void forceReloadList(UserListType type) {}

};

BlockGrabber* BlockGrabber::s_instance = nullptr;

$on_game(Loaded) {
	BlockGrabber::start();
	ButtonSettingPressedEventV3(Mod::get(), "import-from-revisedlevelcells").listen([](const auto btn) {
		if (btn == "button") {
			BlockManager::get()->importFromRevisedLevelCells();
		}
	}).leak();
	ButtonSettingPressedEventV3(Mod::get(), "import-from-variouscommenttweaks").listen([](const auto btn) {
		if (btn == "button") {
			BlockManager::get()->importFromVariousCommentTweaks();
		}
	}).leak();
}