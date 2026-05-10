#pragma once

#include "Common.hxx"

#include <algorithm>
#include <draw/units/TextHeight.hxx>
#include <glaze/glaze.hpp>
#include <ui/container/CardContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/container/MinimumContainer.hxx>
#include <ui/container/ScrollContainer.hxx>
#include <ui/container/SwitchContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/common/Label.hxx>
#include <ui/pressable/TextButton.hxx>
#include <ui/input/LineInput.hxx>
#include <ui/input/Segmented.hxx>
#include <ui/Control.hxx>

using namespace sui;

// State used only by the configuration pages.
struct ConfigTabState {
	struct UserRecord {
		std::string mEmail;
		std::string mDisplayName;
		std::string mStatus;
		std::vector<int> mGroups;
	};
	struct GroupSettings {
		bool mCanAccessDashboard = false;
		bool mCanManageUsers = false;
		bool mCanManageGroups = false;
		bool mCanViewMediaLibrary = false;
		bool mCanUploadMediaLibrary = false;
		bool mCanDeleteMediaLibrary = false;
		bool mCanEditSchedule = false;
		bool mCanViewAnalytics = false;
		bool mCanManageSystemSettings = false;
	};
	struct GroupRecord {
		int mId = 0;
		std::string mName;
		GroupSettings mSettings;
	};

	enum struct UsersTab {
		USERS,
		GROUPS
	};
	UsersTab mUsersTab = UsersTab::USERS;

	float mPermissionsScroll = 0.0f;
	float mGroupListScroll = 0.0f;
	float mUserListScroll = 0.0f;
	float mUserDetailsScroll = 0.0f;
	float mAssignedGroupsScroll = 0.0f;
	float mAvailableGroupsScroll = 0.0f;

	std::vector<GroupRecord> mGroups{
		{
			1,
			"Administrators",
			{
				true,
				true,
				true,
				true,
				true,
				true,
				true,
				true,
				true
			}
		},
		{
			2,
			"Programming",
			{
				true,
				false,
				false,
				true,
				false,
				false,
				true,
				true,
				false
			}
		},
		{
			3,
			"Newsroom",
			{
				true,
				false,
				false,
				true,
				true,
				false,
				true,
				true,
				false
			}
		},
		{
			4,
			"Volunteers",
			{
				true,
				false,
				false,
				false,
				false,
				false,
				false,
				false,
				false
			}
		}
	};
	std::vector<std::string> mGroupList{
		"Administrators",
		"Programming",
		"Newsroom",
		"Volunteers"
	};
	int mSelectedGroup = 0;
	int mSelectedGroupId = 1;
	std::string mSelectedGroupName = "Administrators";
	bool mGroupCanAccessDashboard = true;
	bool mGroupCanManageUsers = true;
	bool mGroupCanManageGroups = true;
	bool mGroupCanViewMediaLibrary = true;
	bool mGroupCanUploadMediaLibrary = true;
	bool mGroupCanDeleteMediaLibrary = true;
	bool mGroupCanEditSchedule = true;
	bool mGroupCanViewAnalytics = true;
	bool mGroupCanManageSystemSettings = true;

	std::vector<UserRecord> mUsers{
		{
			"mgorn1@unh.newhaven.edu",
			"Michael Gorney",
			"Active",
			{ 1, 2 }
		},
		{
			"wchieng1@unh.newhaven.edu",
			"William Chieng",
			"Active",
			{ 2, 3 }
		},
		{
			"bbarber@newhaven.edu",
			"Bruce Barber",
			"Active",
			{ 1 }
		}
	};
	std::vector<std::string> mUserList{
		"mgorn1@unh.newhaven.edu",
		"wchieng1@unh.newhaven.edu",
		"bbarber@newhaven.edu"
	};
	int mSelectedUser = 0;
	std::string mSelectedUserEmail = "mgorn1@unh.newhaven.edu";
	std::string mSelectedUserName = "Michael Gorney";
	std::string mSelectedUserStatus = "Active";
	std::vector<std::string> mAssignedGroupList{
		"Administrators",
		"Programming"
	};
	int mSelectedAssignedGroup = 0;
	std::vector<std::string> mAvailableGroupList{
		"Newsroom",
		"Volunteers"
	};
	int mSelectedAvailableGroup = 0;

	std::string mIcecastUrl = "https://wnhu-stream1.newhaven.edu:8051/stationengine";
};
static inline ConfigTabState gConfigState;

static inline int clampSelectionIndex(int index, int count) {
	if (count <= 0)
		return -1;
	if (index < 0)
		return 0;
	return std::min(index, count - 1);
}

static inline int indexOfGroupId(const ConfigTabState& state, int id) {
	for (int index = 0; index < static_cast<int>(state.mGroups.size()); ++index) {
		if (state.mGroups.at(index).mId == id)
			return index;
	}
	return -1;
}

static inline std::string groupNameForId(const ConfigTabState& state, int id) {
	const int index = indexOfGroupId(state, id);
	return index >= 0 ? state.mGroups.at(index).mName : "";
}

static inline int groupIdForDisplayName(const ConfigTabState& state, const std::string_view name) {
	for (const auto& group : state.mGroups) {
		if (group.mName == name)
			return group.mId;
	}
	return 0;
}

static inline void rebuildGroupList(ConfigTabState& state) {
	state.mGroupList.clear();
	for (const auto& group : state.mGroups)
		state.mGroupList.push_back(group.mName);
}

static inline void persistSelectedGroup(ConfigTabState& state) {
	if (state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size()))
		return;

	auto& settings = state.mGroups.at(state.mSelectedGroup).mSettings;
	settings.mCanAccessDashboard = state.mGroupCanAccessDashboard;
	settings.mCanManageUsers = state.mGroupCanManageUsers;
	settings.mCanManageGroups = state.mGroupCanManageGroups;
	settings.mCanViewMediaLibrary = state.mGroupCanViewMediaLibrary;
	settings.mCanUploadMediaLibrary = state.mGroupCanUploadMediaLibrary;
	settings.mCanDeleteMediaLibrary = state.mGroupCanDeleteMediaLibrary;
	settings.mCanEditSchedule = state.mGroupCanEditSchedule;
	settings.mCanViewAnalytics = state.mGroupCanViewAnalytics;
	settings.mCanManageSystemSettings = state.mGroupCanManageSystemSettings;
}

static inline void syncSelectedGroup(ConfigTabState& state) {
	rebuildGroupList(state);
	if (state.mGroups.empty() || state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size())) {
		state.mSelectedGroup = -1;
		state.mSelectedGroupId = 0;
		state.mSelectedGroupName = "No group selected";
		state.mGroupCanAccessDashboard = false;
		state.mGroupCanManageUsers = false;
		state.mGroupCanManageGroups = false;
		state.mGroupCanViewMediaLibrary = false;
		state.mGroupCanUploadMediaLibrary = false;
		state.mGroupCanDeleteMediaLibrary = false;
		state.mGroupCanEditSchedule = false;
		state.mGroupCanViewAnalytics = false;
		state.mGroupCanManageSystemSettings = false;
		return;
	}

	state.mSelectedGroupId = state.mGroups.at(state.mSelectedGroup).mId;
	state.mSelectedGroupName = state.mGroups.at(state.mSelectedGroup).mName;
	const auto& settings = state.mGroups.at(state.mSelectedGroup).mSettings;
	state.mGroupCanAccessDashboard = settings.mCanAccessDashboard;
	state.mGroupCanManageUsers = settings.mCanManageUsers;
	state.mGroupCanManageGroups = settings.mCanManageGroups;
	state.mGroupCanViewMediaLibrary = settings.mCanViewMediaLibrary;
	state.mGroupCanUploadMediaLibrary = settings.mCanUploadMediaLibrary;
	state.mGroupCanDeleteMediaLibrary = settings.mCanDeleteMediaLibrary;
	state.mGroupCanEditSchedule = settings.mCanEditSchedule;
	state.mGroupCanViewAnalytics = settings.mCanViewAnalytics;
	state.mGroupCanManageSystemSettings = settings.mCanManageSystemSettings;
}

static inline void syncSelectedUser(ConfigTabState& state) {
	if (state.mUsers.empty() || state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size())) {
		state.mSelectedUser = -1;
		state.mSelectedUserEmail = "No user selected";
		state.mSelectedUserName = "";
		state.mSelectedUserStatus = "";
		state.mAssignedGroupList.clear();
		state.mAvailableGroupList = state.mGroupList;
		state.mSelectedAssignedGroup = -1;
		state.mSelectedAvailableGroup = state.mAvailableGroupList.empty() ? -1 : 0;
		return;
	}

	const auto& user = state.mUsers.at(state.mSelectedUser);
	state.mSelectedUserEmail = user.mEmail;
	state.mSelectedUserName = user.mDisplayName;
	state.mSelectedUserStatus = user.mStatus;
	state.mAssignedGroupList.clear();
	for (const auto& groupId : user.mGroups) {
		const auto groupName = groupNameForId(state, groupId);
		if (!groupName.empty())
			state.mAssignedGroupList.push_back(groupName);
	}
	state.mSelectedAssignedGroup = clampSelectionIndex(state.mSelectedAssignedGroup, static_cast<int>(state.mAssignedGroupList.size()));

	state.mAvailableGroupList.clear();
	for (const auto& group : state.mGroups) {
		if (std::find(user.mGroups.begin(), user.mGroups.end(), group.mId) == user.mGroups.end()) {
			state.mAvailableGroupList.push_back(group.mName);
		}
	}
	state.mSelectedAvailableGroup = clampSelectionIndex(state.mSelectedAvailableGroup, static_cast<int>(state.mAvailableGroupList.size()));
}

static inline void requestIcecastUrl(sui::Websocket* ws) {
	if (ws == nullptr)
		return;
	ws->send_action<"config.icecast_url.get">();
}

static inline void applyIcecastUrl(sui::Websocket* ws, const std::string_view url) {
	if (ws == nullptr)
		return;

	glz::generic payload;
	payload["url"] = std::string{ url };
	ws->send_action<"config.icecast_url.set">(payload);
}

static inline ConfigTabState::GroupSettings groupSettingsFromJson(const glz::generic& group) {
	return {
		group.contains("can_access_dashboard") ? group["can_access_dashboard"].get<bool>() : false,
		group.contains("can_manage_users") ? group["can_manage_users"].get<bool>() : false,
		group.contains("can_manage_groups") ? group["can_manage_groups"].get<bool>() : false,
		group.contains("can_view_media_library") ? group["can_view_media_library"].get<bool>() : false,
		group.contains("can_upload_media_library") ? group["can_upload_media_library"].get<bool>() : false,
		group.contains("can_delete_media_library") ? group["can_delete_media_library"].get<bool>() : false,
		group.contains("can_edit_schedule") ? group["can_edit_schedule"].get<bool>() : false,
		group.contains("can_view_analytics") ? group["can_view_analytics"].get<bool>() : false,
		group.contains("can_manage_system_settings") ? group["can_manage_system_settings"].get<bool>() : false
	};
}

static inline void requestUserGroupState(sui::Websocket* ws) {
	if (ws == nullptr)
		return;
	ws->send_action<"config.user_group_state.get">();
}

static inline glz::generic selectedGroupPermissionsPayload(const ConfigTabState& state) {
	glz::generic permissions;
	permissions["can_access_dashboard"] = state.mGroupCanAccessDashboard;
	permissions["can_manage_users"] = state.mGroupCanManageUsers;
	permissions["can_manage_groups"] = state.mGroupCanManageGroups;
	permissions["can_view_media_library"] = state.mGroupCanViewMediaLibrary;
	permissions["can_upload_media_library"] = state.mGroupCanUploadMediaLibrary;
	permissions["can_delete_media_library"] = state.mGroupCanDeleteMediaLibrary;
	permissions["can_edit_schedule"] = state.mGroupCanEditSchedule;
	permissions["can_view_analytics"] = state.mGroupCanViewAnalytics;
	permissions["can_manage_system_settings"] = state.mGroupCanManageSystemSettings;
	return permissions;
}

static inline void sendSelectedUserUpdate(sui::Websocket* ws, const std::string_view currentEmail, const ConfigTabState& state) {
	if (ws == nullptr)
		return;
	if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size()))
		return;

	glz::generic payload;
	payload["current_email"] = std::string{ currentEmail };
	payload["email"] = state.mSelectedUserEmail;
	payload["display_name"] = state.mSelectedUserName;
	payload["status"] = state.mSelectedUserStatus;
	ws->send_action<"config.user.update">(payload);
}

static inline void sendSelectedGroupUpdate(sui::Websocket* ws, const ConfigTabState& state) {
	if (ws == nullptr)
		return;
	if (state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size()))
		return;

	glz::generic payload;
	payload["group_id"] = state.mSelectedGroupId;
	payload["name"] = state.mSelectedGroupName;
	payload["permissions"] = selectedGroupPermissionsPayload(state);
	ws->send_action<"config.group.update">(payload);
}

static inline void assignGroupToUser(sui::Websocket* ws, const std::string_view userEmail, int groupId) {
	if (ws == nullptr)
		return;

	glz::generic payload;
	payload["user_email"] = std::string{ userEmail };
	payload["group_id"] = groupId;
	ws->send_action<"config.user.group.assign">(payload);
}

static inline void removeGroupFromUser(sui::Websocket* ws, const std::string_view userEmail, int groupId) {
	if (ws == nullptr)
		return;

	glz::generic payload;
	payload["user_email"] = std::string{ userEmail };
	payload["group_id"] = groupId;
	ws->send_action<"config.user.group.remove">(payload);
}

static inline int indexOfUserEmail(const ConfigTabState& state, const std::string_view email) {
	for (int index = 0; index < static_cast<int>(state.mUsers.size()); ++index) {
		if (state.mUsers.at(index).mEmail == email)
			return index;
	}
	return -1;
}

static inline void applyUserGroupState(ConfigTabState& state, const glz::generic& data) {
	const std::string selectedUserEmail = state.mSelectedUserEmail;
	const int selectedGroupId = state.mSelectedGroupId;

	state.mUsers.clear();
	state.mUserList.clear();
	state.mGroups.clear();

	if (data.contains("groups") && data["groups"].is_array()) {
		for (const auto& group : data["groups"].get_array()) {
			if (!group.is_object() || !group.contains("id") || !group.contains("name"))
				continue;

			state.mGroups.push_back({
				static_cast<int>(group["id"].get<double>()),
				group["name"].get_string(),
				groupSettingsFromJson(group)
			});
		}
	}

	if (data.contains("users") && data["users"].is_array()) {
		for (const auto& user : data["users"].get_array()) {
			if (!user.is_object() || !user.contains("email"))
				continue;

			ConfigTabState::UserRecord record;
			record.mEmail = user["email"].get_string();
			record.mDisplayName = user.contains("display_name") ? user["display_name"].get_string() : "";
			record.mStatus = user.contains("status") ? user["status"].get_string() : "";

			if (user.contains("groups") && user["groups"].is_array()) {
				for (const auto& group : user["groups"].get_array()) {
					record.mGroups.push_back(static_cast<int>(group.get<double>()));
				}
			}

			state.mUsers.push_back(record);
			state.mUserList.push_back(record.mEmail);
		}
	}

	rebuildGroupList(state);
	state.mSelectedGroup = indexOfGroupId(state, selectedGroupId);
	if (state.mSelectedGroup < 0)
		state.mSelectedGroup = clampSelectionIndex(state.mSelectedGroup, static_cast<int>(state.mGroups.size()));
	syncSelectedGroup(state);

	state.mSelectedUser = indexOfUserEmail(state, selectedUserEmail);
	if (state.mSelectedUser < 0)
		state.mSelectedUser = clampSelectionIndex(state.mSelectedUser, static_cast<int>(state.mUsers.size()));
	syncSelectedUser(state);
}

static inline void applyGroupUpdate(ConfigTabState& state, const glz::generic& data) {
	if (!data.contains("group_id") || !data.contains("group") || !data["group"].is_object())
		return;

	const auto groupId = static_cast<int>(data["group_id"].get<double>());
	const auto& group = data["group"];
	if (!group.contains("id") || !group.contains("name"))
		return;

	const int index = indexOfGroupId(state, groupId);
	if (index < 0 || index >= static_cast<int>(state.mGroups.size()))
		return;

	state.mGroups.at(index).mId = static_cast<int>(group["id"].get<double>());
	state.mGroups.at(index).mName = group["name"].get_string();
	state.mGroups.at(index).mSettings = groupSettingsFromJson(group);

	syncSelectedGroup(state);
	syncSelectedUser(state);
}

// A button control that changes to the page 'id_v' when pressed.
template<fixed_string text_v = "", int id_v = 0>
static constexpr auto ConfigTabButton = Control.of(MarginContainer.margin<glm::vec4{10.0f}>()).with<[] {
	return Control.of(TextButton.text_color<Colors::WHITE>().margin<glm::vec4{10.0f}>().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
		state.mConfigTab = id_v;
	}>().template text<text_v>().template color<CardColor>());
}>();

// Outline for each page
struct OutlineContainerImpl {
	void draw(sdu::Drawing& d, auto& state, Layout& lyt, auto& wrapper) { //Balls
		auto mask = d.derive(sdu::Drawing::Type::MASK); // Pulls down settings from parents
		mask.draw <sdu::Rect>(glm::vec2{},mask.getResolution(), Colors::BLACK);
		mask.draw <sdu::RectRounded>(lyt.min(), lyt.max(), 5,Colors::WHITE);
		mask.draw <sdu::Rect>(lyt.min() + glm::vec2{5}, lyt.max() - glm::vec2{5}, Colors::BLACK);
		auto outline = d.derive();
		outline.draw <sdu::RectRounded>(lyt.min(), lyt.max(), 5,Colors::WHITE);
		d.draw <sdu::Drawing>(outline,mask);
		wrapper.forEach([&](auto& cell) {
			cell.mControl.draw(d, state);
		});
	}
};
static constexpr OutlineContainerImpl OutlineContainer;

struct SelectionChanged {};
struct SelectionChanging {
	int mOldSelection = -1;
	int mNewSelection = -1;
};
template<typename list_t = Member, typename selected_t = Member, typename bind_t = Bind>
struct SelectionListImpl {
	template<auto list_ptr, typename new_list_t = Member::var<list_ptr>>
	[[nodiscard]] consteval decltype(auto) uses_list() const {
		return sui::poof<SelectionListImpl<new_list_t, selected_t, bind_t>>();
	}
	template<auto select_ptr, typename new_select_t = Member::var<select_ptr>>
	[[nodiscard]] consteval decltype(auto) uses() const {
		return sui::poof<SelectionListImpl<list_t, new_select_t, bind_t>>();
	}
	template<typename new_bind_t>
	[[nodiscard]] consteval decltype(auto) that() const {
		return sui::poof<SelectionListImpl<list_t, selected_t, new_bind_t>>();
	}
	template<auto new_bind_v>
	consteval decltype(auto) that() const {
		return sui::poof<SelectionListImpl<list_t, selected_t, typename Bind::template fn<new_bind_v>>>();
	}

	const std::vector<std::string>& getList(auto& state) const {
		static_assert(std::same_as<std::decay_t<typename list_t::value_type>, std::vector<std::string>>, "The list for SelectionList must be a binding to a std::vector<std::string>");
		return list_t::get(state);
	}
	int getSelected(auto& state) const {
		return selected_t::get(state);
	}
	void setSelected(auto& state, auto v) {
		selected_t::set(state, v);
	}

	void calcLayout(Drawing& d, auto& state, Layout& lyt, auto& wrapper) {
		auto& list = getList(state);
		mFattest = {};
		for (const auto& str : list) {
			mFattest = glm::max(mFattest, d.calc<TextSize>(str, 16.0f));
		}
		lyt.mMinSize = {
			mFattest.x + Padding.x + Padding.z,
			list.size() * (mFattest.y + Padding.y + Padding.w)
		};
	}

	void draw(Drawing& d, auto& state, Layout& lyt, auto& wrapper) {
		auto& list = getList(state);
		auto cursor = lyt.pos() + glm::vec2{ Padding.x, Padding.y };
		for (auto i = 0; i < list.size(); i++) {
			std::string_view str = list.at(i);
			if (getSelected(state) == i) {
				const auto rowMin = glm::vec2{ lyt.pos().x, cursor.y - Padding.y };
				const auto rowMax = rowMin + glm::vec2{ lyt.mMinSize.x, mFattest.y + Padding.y + Padding.w };
				d.draw<Rect>(rowMin, rowMax);
				d.draw<Text>(cursor, str, 16.0f, Colors::BLACK);
			} else {
				d.draw<Text>(cursor, str, 16.0f);
			}
			cursor.y += mFattest.y + Padding.y + Padding.w;
		}
	}

	template<typename event_t>
	void preEventHook(event_t* event, auto& state, Layout& layout, auto& wrapper) {}

	template<typename event_t>
	void on(event_t* event, auto& state, auto& lyt, auto& wrapper) {
		preEventHook(event, state, lyt, wrapper);

		using state_t = std::decay_t<decltype(state)>;
		using layout_t = std::decay_t<decltype(lyt)>;
		using wrapper_t = std::decay_t<decltype(wrapper)>;
		using binder = bind_t::template binder<event_t, state_t, layout_t, wrapper_t>;
		// If our handler is void then we don't want to handle the event
		if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
			binder::on(event, state, lyt, wrapper);
		}
	}

	void preEventHook(MouseButton* event, auto& state, Layout& lyt, auto& wrapper) {
		if (not event->mPressed)
			return;
		if (not lyt.overlaps(event->mPosition))
			return;

		const auto pos = lyt.pos();
		auto& list = getList(state);
		for (auto i = 0; i < list.size(); i++) {
			const auto groupY = (mFattest.y + Padding.y + Padding.w) * i + pos.y;
			Region groupReg = glm::vec4{ pos.x, groupY, pos.x + lyt.mMinSize.x, groupY + mFattest.y + Padding.y + Padding.w };
			if (groupReg.overlaps(event->mPosition)) {
				SelectionChanging changing{
					getSelected(state),
					i
				};
				on(&changing, state, lyt, wrapper);
				setSelected(state, i);
				SelectionChanged changed{};
				on(&changed, state, lyt, wrapper);
				return;
			}
		}
	}

	// Fat as in occupying the largest space
	glm::vec2 mFattest{};
	static constexpr glm::vec4 Padding{ 6.0f, 2.0f, 10.0f, 2.0f };
};
static constexpr SelectionListImpl SelectionList;

template<fixed_string label, auto member_v>
static constexpr auto GroupPermissionLabel = Control.mixin(MarginContainer).of(HContainer).cells<Shrink>().template with<[] {
	return Control.of(Checkbox.uses<member_v>().template that<[](CheckboxChecked* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
		if (state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size()))
			return;

		auto& app = reinterpret_cast<DashboardApp&>(App::inst());
		if (app.mBackendSocket.has_value())
			sendSelectedGroupUpdate(&app.mBackendSocket.value(), state);
	}>());
}>().template with<[] {
	return Control.of(MarginContainer).with<[] {
		return Control.of(Label.text<label>());
	}>();
}>();

struct GroupSelectHandler {
	static void on(SelectionChanging* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
		if (event->mOldSelection >= 0)
			persistSelectedGroup(state);
	}
	static void on(SelectionChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
		syncSelectedGroup(state);
	}
};
struct UserSelectHandler {
	static void on(SelectionChanging* event, ConfigTabState& state, auto& lyt, auto& wrapper) {}
	static void on(SelectionChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
		syncSelectedUser(state);
	}
};
struct AssignedGroupSelectHandler {
	static void on(SelectionChanging* event, ConfigTabState& state, auto& lyt, auto& wrapper) {}
	static void on(SelectionChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {}
};
struct AvailableGroupSelectHandler {
	static void on(SelectionChanging* event, ConfigTabState& state, auto& lyt, auto& wrapper) {}
	static void on(SelectionChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {}
};

static constexpr auto UserConfiguration = [] {
	return Control.use<&gConfigState>().of(VContainer).with<Shrink, [] {
		return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
			return Control.of(CenterContainer).with<[] {
				return Control.of(Segmented.uses<&ConfigTabState::mUsersTab>()).with<[] {
					return Control.of(Label.text<"Users">());
				}>().with<[] {
					return Control.of(Label.text<"Groups">());
				}>();
			}>();
		}>();
	}>().with<[] {
		return Control.of(SwitchContainer.uses<&ConfigTabState::mUsersTab>()).with<[] {
			return Control.of(HContainer).with<Shrink, [] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(VContainer).with<Shrink, [] {
						return Control.of(Label.text<"Users">().align_x<AlignmentX::Left>());
					}>().with<[] {
						return Control.of(CardContainer.color<Colors::WHITE.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
							return Control.of(SelectionList.uses_list<&ConfigTabState::mUserList>().uses<&ConfigTabState::mSelectedUser>().that<Binds::handler<UserSelectHandler>>());
						}>();
					}>();
				}>();
			}>().with<[] {
				return Control.of(VContainer).cells<Shrink>().mixin(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(Label.text<"Email">().align_x<AlignmentX::Left>());
					}>().with<[] { return Control.of(Spacer); }>().with<[] {
						return Control.of(LineInput.uses<&ConfigTabState::mSelectedUserEmail>().that<[](LineChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
							if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size()))
								return;

							const auto currentEmail = state.mUsers.at(state.mSelectedUser).mEmail;
							auto& user = state.mUsers.at(state.mSelectedUser);
							user.mEmail = state.mSelectedUserEmail;
							state.mUserList.at(state.mSelectedUser) = state.mSelectedUserEmail;

							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								sendSelectedUserUpdate(&app.mBackendSocket.value(), currentEmail, state);
						}>());
					}>();
				}>().with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(Label.text<"Name">().align_x<AlignmentX::Left>());
					}>().with<[] { return Control.of(Spacer); }>().with<[] {
						return Control.of(LineInput.uses<&ConfigTabState::mSelectedUserName>().that<[](LineChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
							if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size()))
								return;

							state.mUsers.at(state.mSelectedUser).mDisplayName = state.mSelectedUserName;

							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								sendSelectedUserUpdate(&app.mBackendSocket.value(), state.mUsers.at(state.mSelectedUser).mEmail, state);
						}>());
					}>();
				}>().with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(Label.text<"Status">().align_x<AlignmentX::Left>());
					}>().with<[] { return Control.of(Spacer); }>().with<[] {
						return Control.of(LineInput.uses<&ConfigTabState::mSelectedUserStatus>().that<[](LineChanged* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
							if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size()))
								return;

							state.mUsers.at(state.mSelectedUser).mStatus = state.mSelectedUserStatus;

							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								sendSelectedUserUpdate(&app.mBackendSocket.value(), state.mUsers.at(state.mSelectedUser).mEmail, state);
						}>());
					}>();
				}>().with<[] {
					return Control.of(Label.text<"Assigned Groups">().align_x<AlignmentX::Left>());
				}>().with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(CardContainer.color<Colors::WHITE.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
							return Control.of(SelectionList.uses_list<&ConfigTabState::mAssignedGroupList>().uses<&ConfigTabState::mSelectedAssignedGroup>().that<Binds::handler<AssignedGroupSelectHandler>>());
						}>();
					}>().with<Shrink, [] {
						return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
							return Control.of(VContainer).cells<Shrink>().with<[] {
								return Control.of(TextButton.text<"Remove">().color<Colors::RED>().that<[](ButtonPressed* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
									gConfirmationState.askYN("Unassign group?", [&state] {
										if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size())) {
											gConfirmationState.closeDialog();
											return;
										}
										if (state.mSelectedAssignedGroup < 0 || state.mSelectedAssignedGroup >= static_cast<int>(state.mAssignedGroupList.size())) {
											gConfirmationState.closeDialog();
											return;
										}

										const auto userEmail = state.mUsers.at(state.mSelectedUser).mEmail;
										auto& groups = state.mUsers.at(state.mSelectedUser).mGroups;
										const auto groupName = state.mAssignedGroupList.at(state.mSelectedAssignedGroup);
										const auto groupId = groupIdForDisplayName(state, groupName);
										if (groupId == 0) {
											gConfirmationState.closeDialog();
											return;
										}
										auto it = std::remove(groups.begin(), groups.end(), groupId);
										groups.erase(it, groups.end());
										syncSelectedUser(state);

										auto& app = reinterpret_cast<DashboardApp&>(App::inst());
										if (app.mBackendSocket.has_value())
											removeGroupFromUser(&app.mBackendSocket.value(), userEmail, groupId);

										gConfirmationState.closeDialog();
									}, [] {
										gConfirmationState.closeDialog();
									});
								}>());
							}>();
						}>();
					}>();
				}>().with<[] {
					return Control.of(Label.text<"Available Groups">().align_x<AlignmentX::Left>());
				}>().with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(CardContainer.color<Colors::WHITE.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
							return Control.of(SelectionList.uses_list<&ConfigTabState::mAvailableGroupList>().uses<&ConfigTabState::mSelectedAvailableGroup>().that<Binds::handler<AvailableGroupSelectHandler>>());
						}>();
					}>().with<Shrink, [] {
						return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
							return Control.of(VContainer).cells<Shrink>().with<[] {
								return Control.of(TextButton.text<"Assign">().that<[](ButtonPressed* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
									if (state.mSelectedUser < 0 || state.mSelectedUser >= static_cast<int>(state.mUsers.size()))
										return;
									if (state.mSelectedAvailableGroup < 0 || state.mSelectedAvailableGroup >= static_cast<int>(state.mAvailableGroupList.size()))
										return;

									const auto userEmail = state.mUsers.at(state.mSelectedUser).mEmail;
									const auto groupName = state.mAvailableGroupList.at(state.mSelectedAvailableGroup);
									const auto groupId = groupIdForDisplayName(state, groupName);
									if (groupId == 0)
										return;
									state.mUsers.at(state.mSelectedUser).mGroups.push_back(groupId);
									syncSelectedUser(state);

									auto& app = reinterpret_cast<DashboardApp&>(App::inst());
									if (app.mBackendSocket.has_value())
										assignGroupToUser(&app.mBackendSocket.value(), userEmail, groupId);
								}>());
							}>();
						}>();
					}>();
				}>().with<[] {
					return Control.of(HContainer).with<Shrink, [] {
						return Control.of(TextButton.text<"Reset Password">().color<Colors::GRAY>().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
							gConfirmationState.askYN("Are you sure?", [] {
								gConfirmationState.closeDialog();
							}, [] {
								gConfirmationState.closeDialog();
							});
						}>>());
					}>();
				}>();
			}>();
		}>().with<[] {
			return Control.of(HContainer).with<Shrink, [] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(VContainer).with<Shrink, [] {
						return Control.of(HContainer).mixin(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
							return Control.of(TextButton.text<"+ New">().that<[](ButtonPressed* event, ConfigTabState& state, auto& lyt, auto& wrapper) {
								auto& app = reinterpret_cast<DashboardApp&>(App::inst());
								if (app.mBackendSocket.has_value())
									app.mBackendSocket->send_action<"config.group.create">();
							}>());
						}>().with<[] {
							return Control.of(TextButton.color<Colors::RED>().text<"- Del">().that<[](ButtonPressed* event, ConfigTabState& state, Layout& lyt, auto& wrapper) {
								gConfirmationState.askYN("Delete group?", [&state] {
									if (state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size()))
										return;

									glz::generic payload;
									payload["group_id"] = state.mSelectedGroupId;
									auto& app = reinterpret_cast<DashboardApp&>(App::inst());
									if (app.mBackendSocket.has_value())
										app.mBackendSocket->send_action<"config.group.delete">(payload);
								});
							}>());
						}>();
					}>().with<[] {
						return Control.of(CardContainer.color<Colors::WHITE.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
							return Control.of(ScrollContainer.uses<&ConfigTabState::mGroupListScroll>()).with<[] {
								return Control.of(SelectionList.uses_list<&ConfigTabState::mGroupList>().uses<&ConfigTabState::mSelectedGroup>().that<Binds::handler<GroupSelectHandler>>());
							}>();
						}>();
					}>();
				}>();
			}>().with<[] {
				return Control.of(ScrollContainer.uses<&ConfigTabState::mPermissionsScroll>()).with<[] {
					return Control.of(VContainer).cells<Shrink>().with<[] {
						return Control.of(HContainer).with<Shrink, [] {
							return Control.of(Label.text<"Group Name">());
						}>().with<[] { return Control.of(Spacer); }>().with<[] {
							return Control.of(LineInput.uses<&ConfigTabState::mSelectedGroupName>().that<[](LineChanged* event, ConfigTabState& state, Layout& lyt, auto& wrapper) {
								if (state.mSelectedGroup < 0 || state.mSelectedGroup >= static_cast<int>(state.mGroups.size())) {
									state.mSelectedGroupName = "No group selected";
									return;
								}

								state.mGroups.at(state.mSelectedGroup).mName = state.mSelectedGroupName;
								rebuildGroupList(state);
								persistSelectedGroup(state);
								syncSelectedUser(state);

								auto& app = reinterpret_cast<DashboardApp&>(App::inst());
								if (app.mBackendSocket.has_value())
									sendSelectedGroupUpdate(&app.mBackendSocket.value(), state);
							}>());
						}>();
					}>().with<[] {
						return GroupPermissionLabel<"Can access dashboard", &ConfigTabState::mGroupCanAccessDashboard>;
					}>().with<[] {
						return GroupPermissionLabel<"Can manage users", &ConfigTabState::mGroupCanManageUsers>;
					}>().with<[] {
						return GroupPermissionLabel<"Can manage groups", &ConfigTabState::mGroupCanManageGroups>;
					}>().with<[] {
						return GroupPermissionLabel<"Can view Media Library", &ConfigTabState::mGroupCanViewMediaLibrary>;
					}>().with<[] {
						return GroupPermissionLabel<"Can upload to Media Library", &ConfigTabState::mGroupCanUploadMediaLibrary>;
					}>().with<[] {
						return GroupPermissionLabel<"Can delete from Media Library", &ConfigTabState::mGroupCanDeleteMediaLibrary>;
					}>().with<[] {
						return GroupPermissionLabel<"Can edit schedule", &ConfigTabState::mGroupCanEditSchedule>;
					}>().with<[] {
						return GroupPermissionLabel<"Can view analytics", &ConfigTabState::mGroupCanViewAnalytics>;
					}>().with<[] {
						return GroupPermissionLabel<"Can manage system settings", &ConfigTabState::mGroupCanManageSystemSettings>;
					}>();
				}>();
			}>();
		}>();
	}>();
};

static constexpr auto MediaConfiguration = [] {
	return Control.use<&gConfigState>().of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
		return Control.of(VContainer).cells<Shrink>().with<[] {
			return Control.of(HContainer).with<Shrink, [] {
				return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
					return Control.of(Label.text<"Icecast URL">());
				}>();
			}>().with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(CardContainer.color<Colors::BLACK>()).with<[] {
							return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
								return Control.of(LineInput.uses<&ConfigTabState::mIcecastUrl>());
							}>();
						}>();
					}>().with<Shrink, [] { return Control.of(Spacer); }>().with<Shrink, [] {
						return Control.of(TextButton.text<"Reset">().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								requestIcecastUrl(&app.mBackendSocket.value());
						}>());
					}>().with<Shrink, [] { return Control.of(Spacer); }>().with<Shrink, [] {
						return Control.of(TextButton.text<"Apply">().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								applyIcecastUrl(&app.mBackendSocket.value(), state.mIcecastUrl);
						}>());
					}>();
				}>();
			}>();
		}>();
	}>();
};

// The main config tab control
static constexpr auto ConfigTab = Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
	return Control.of(CardContainer.color<CardColor>()).with<[] {
		return Control.of(VContainer).with<Shrink, [] {
			return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
				return Control.of(Label.text<"Configuration">());
			}>();
		}>().with<[] {
			return Control.of(HContainer).with<Shrink, [] {
				return Control.mixin(MinimumContainer.size<glm::vec2{ 150.0f, 10.0f }>()).of(VContainer).cells<Shrink>().with<[] {
					return ConfigTabButton<"Users", 0>;
				}>().with<[] {
					return ConfigTabButton<"Media", 1>;
				}>().with<[] {
					return ConfigTabButton< "Debug Options", 2>;
				}>();
			}>().with<[] {
				return Control.of(SwitchContainer.vertical().uses<&DashboardState::mConfigTab>()).with<[] {
					return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
						return Control.of(OutlineContainer).with<UserConfiguration>();
					}>();
				}>().with<[] {
					return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
						return Control.of(OutlineContainer).with<MediaConfiguration>();
					}>();
				}>().with<[] {
					return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
						return Control.of(OutlineContainer).mixin(MarginContainer.margin<glm::vec4{ 15.0f }>()).with<Shrink, [] {
							return Control.of(VContainer).cells<Shrink>().with<[] {
								return Control.of(HContainer).with<Shrink, [] {
									return Control.of(Label.text<"Debug Options">());
								}>();
							}>().with<[] {
								return Control.of(HContainer).with<Shrink, [] {
									return CheckLabel<"Toggle Scaling", &DashboardState::mToggleScaling>;

								}>();
							}>().with<[] {
								return Control.of(HContainer).with<Shrink, [] {
									return CheckLabel<"Toggle Frames Per Second", &DashboardState::mToggleFPS>;
								}>();
							}>().with<[] {
								return CheckLabel<"Toggle Safe Area", &DashboardState::mToggleSafeArea>;
							}>();
						}>();
					}>();
				}>();
			}>();
		}>();
	}>();
}>();
