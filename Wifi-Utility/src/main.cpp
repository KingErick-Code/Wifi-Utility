#include <string>
#include <vector>
#include <limits>
#include <iostream>
#include <algorithm>

static std::vector<std::string> GetWifiProfiles()
{
	std::vector<std::string> profiles;

	FILE* pPipe = _popen("netsh wlan show profiles", "r");

	if (!pPipe)
	{
		std::cerr << "Failed to execute 'netsh'.\n";

		return profiles;
	}

	char buffer[256];

	while (fgets(buffer, sizeof(buffer), pPipe))
	{
		std::string line(buffer);

		constexpr const char* key = "All User Profile";

		auto pos = line.find(key);

		if (pos == std::string::npos) continue;

		pos = line.find(":", pos);

		if (pos == std::string::npos) continue;

		std::string profile = line.substr(pos + 1);

		// Trim whitespace
		profile.erase(0, profile.find_first_not_of(" \t"));
		profile.erase(profile.find_last_not_of(" \t\r\n") + 1);

		if (!profile.empty()) profiles.push_back(profile);
	}

	_pclose(pPipe);

	std::sort(profiles.begin(), profiles.end());

	return profiles;
}

static bool GetWifiPassword()
{
	auto profiles = GetWifiProfiles();

	if (profiles.empty())
	{
		std::cout << "No saved Wi-Fi profiles found.\n";

		return false;
	}

	std::cout << "\n==================== Saved Wi-Fi Profiles ====================\n";

	for (size_t i = 0; i < profiles.size(); ++i) std::cout << "[" << i + 1 << "] " << profiles[i] << "\n";

	std::cout << "\nSelect a profile (0 = Cancel): ";

	std::string input;
	std::getline(std::cin, input);

	int choice;

	try
	{
		choice = std::stoi(input);
	}
	catch (...)
	{
		std::cout << "Invalid selection.\n";

		return false;
	}

	if (choice == 0) return false;

	if (choice < 1 || choice > static_cast<int>(profiles.size()))
	{
		std::cout << "Selection out of range.\n";

		return false;
	}

	const std::string& wifiName = profiles[choice - 1];

	std::cout << "\nLooking up saved credentials...\n";

	std::string command = "netsh wlan show profile \"" + wifiName + "\" key = clear | findstr \"Key Content\"";

	FILE* pPipe = _popen(command.c_str(), "r");

	if (!pPipe)
	{
		std::cerr << "Failed to execute 'netsh'.\n";

		return false;
	}

	char buffer[256];
	std::string result;

	while (fgets(buffer, sizeof(buffer), pPipe)) result += buffer;

	_pclose(pPipe);

	auto pos = result.find(':');

	std::cout << "\n========================================\n";
	std::cout << "Network Information";
	std::cout << "\n========================================\n";
	std::cout << "SSID\t\t: " << wifiName << "\n";

	if (pos == std::string::npos)
	{
		std::cout << "Password\t: <Not available>";
		std::cout << "\n========================================\n";
		std::cout << "The network may be open or the password couldn't be retreived.\n";

		return false;
	}

	std::string password = result.substr(pos + 1);
	password.erase(0, password.find_first_not_of(" \t"));
	password.erase(password.find_last_not_of(" \t\r\n") + 1);

	std::cout << "Password\t: " << password;

	return true;
}

static void Pause()
{
	std::cout << "\n========================================\n";
	std::cout << "Press Enter to return to the main menu...";
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static void ClearScreen()
{
#ifdef _WIN32
	system("cls");
#else
	std::cout << "\033[2J\033[H";
#endif
}

static void ShowSavedNetworks()
{
	auto profiles = GetWifiProfiles();

	ClearScreen();

	std::cout <<
		"========================================\n"
		"               Saved Networks           \n"
		"========================================\n\n";

	if (profiles.empty())
	{
		std::cout << "No saved Wi-Fi profiles were found.\n";

		return;
	}

	std::cout << "Found " << profiles.size() << (profiles.size() == 1 ? " profile\n\n" : " profiles\n\n");

	for (size_t i = 0; i < profiles.size(); ++i) std::cout << "[" << i + 1 << "] " << profiles[i] << "\n";
}

static int ShowMainMenu()
{
	while (true)
	{
		ClearScreen();

		std::cout <<
			"========================================\n"
			"              Wi-Fi Utility             \n"
			"========================================\n\n"
			"1. View Saved Networks\n"
			"2. Show Network Password\n"
			"Select an option (0 = Exit): ";

		std::string input;
		std::getline(std::cin, input);

		try
		{
			int choice = std::stoi(input);

			if (choice >= 0 && choice <= 2) return choice;
		}
		catch (...)
		{

		}

		std::cout << "\nInvalid option. Please try again.\n";

		Pause();
	}
}

int main()
{
	while (true)
	{
		switch (ShowMainMenu())
		{
		case 0: return 0;
		case 1:
		{
			ShowSavedNetworks();
		} break;
		case 2:
		{
			if (!GetWifiPassword()) return 1;
		} break;
		}

		Pause();
	}
}