/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sui {
	struct ToolbarMenu;

	struct ToolbarItem {
		explicit ToolbarItem(std::string_view name) : mName(name) {};
		virtual ~ToolbarItem() = default;

		[[nodiscard]] std::string_view getName() const { return mName; };
		[[nodiscard]] virtual bool isAction() const { return false; };
		[[nodiscard]] virtual bool isMenu() const { return false; };
		virtual ToolbarMenu* asMenu() { return nullptr; };

		virtual void clicked() const { };
		[[nodiscard]] virtual const std::function<void()>& getCallback() const {
			static std::function cb{[](){}};
			return cb;
		}
	private:
		std::string mName;
	};

	struct ToolbarAction : public ToolbarItem {
		explicit ToolbarAction(std::string_view name) : ToolbarItem(name) {};

		void onClick(const std::function<void()>& callback);
		void clicked() const override;

		[[nodiscard]] bool isAction() const override { return true; };

		[[nodiscard]] const std::function<void()>& getCallback() const override { return mCallback; };
	private:
		std::function<void()> mCallback;
	};

	struct ToolbarMenu : public ToolbarItem {
		explicit ToolbarMenu(std::string_view name) : ToolbarItem(name) {};

		ToolbarAction& addAction(std::string_view name);
		ToolbarMenu& addMenu(std::string_view name);

		[[nodiscard]] const auto& getItems() const { return mItems; };
		[[nodiscard]] bool isMenu() const override { return true; };
		ToolbarMenu* asMenu() override { return this; };
	private:
		std::vector<std::unique_ptr<ToolbarItem>> mItems;
	};

	struct Window;
	struct Toolbar {
		explicit Toolbar(Window& window) : mOwnerWindow(window) {};

		ToolbarMenu& getMenu() { return mMenu; };
		[[nodiscard]] const ToolbarMenu& getMenu() const { return mMenu; };

		[[nodiscard]] Window& getOwner() const { return mOwnerWindow; };

	private:
		Window& mOwnerWindow;
		ToolbarMenu mMenu{"ROOT"};
	};
} // namespace sui
