#pragma once
#include <string>
#include <filesystem>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <condition_variable>

namespace fs = std::filesystem;

/** @brief BuildCommand を表す構造体です。 */
struct BuildCommand
{
	fs::path projectPath; // .csproj ファイルのパス
	std::wstring configuration = L"Release";
};

/** @brief ScriptWatcher を表すクラスです。 */
class ScriptWatcher
{
public:
	using BuildStartCallback = std::function<void()>;
	using ReloadCallback = std::function<void()>;

	/**
	 * @brief ScriptWatcher を構築します。
	 */
	ScriptWatcher() = default;
	~ScriptWatcher() { Stop(); }
	
	/**
	 * @brief スクリプトの変更を監視し、変更があった場合にプロジェクトをビルドしてリロードする機能を開始します。
	 * @param watchDir 監視するディレクトリのパス。
	 * @param buildCommands ビルドするプロジェクトのコマンドリスト。
	 * @param onBuildStart ビルドが開始されたときに呼び出されるコールバック関数。
	 * @param onReloaded スクリプトがリロードされたときに呼び出されるコールバック関数。
	 */
	bool Start(
		const fs::path& watchDir,
		const std::vector<BuildCommand>& buildCommands,
		BuildStartCallback onBuildStart,
		ReloadCallback onReloaded);

	/** @brief スクリプトの監視とリロード機能を停止します。*/
	void Stop();

	/** @brief プロジェクトのビルドを要求します。*/
	void RequestBuild();

	/** @brief ビルド中かどうかを取得します。*/
	bool IsBuildInProgress() const { return m_buildInProgress.load(); }

private:
	// 監視ループとビルド処理
	/**
	 * @brief WatchLoop の処理を行います。
	 */
	void WatchLoop();
	/**
	 * @brief BuildLoop の処理を行います。
	 */
	void BuildLoop();
	/**
	 * @brief BuildProjects の処理を行います。
	 */
	bool BuildProjects();
	/**
	 * @brief BuildProject の処理を行います。
	 */
	bool BuildProject(const BuildCommand& config);

private:
	fs::path m_watchDir;
	std::vector<BuildCommand> m_buildCommands;
	BuildStartCallback m_onBuildStart;
	ReloadCallback m_onReloaded;

	std::thread m_watchThread;
	std::thread m_buildThread;

	std::atomic_bool m_running{ false };
	std::atomic_bool m_pendingBuild{ false };
	std::atomic_bool m_buildInProgress{ false };

	std::mutex m_buildMutex;
	std::condition_variable m_buildCv;
};
