///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  StyleMgr.cpp
/// Description  :  Contains the implementation for UI styles.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "StyleMgr.h"

#include <fstream>
#include <string>

#include "imgui/imgui.h"

#include "Core/Platform/Common/Path.h"
#include "Core/Basics/Base64.h"

namespace Raidcore::UI
{
	CStyleMgr::CStyleMgr(const std::filesystem::path& aDirectory)
		: Directory(aDirectory)
	{
		std::filesystem::create_directories(this->Directory);
	}

	CStyleMgr::~CStyleMgr()
	{
	}

	const std::filesystem::path& CStyleMgr::GetDirectory() const
	{
		return this->Directory;
	}

	void ApplyDefaultStyle()
	{
		try
		{
			ImGuiStyle* style = &ImGui::GetStyle();
			static std::string s_NexusStyleDefault = "AACAPwAAAEEAAABBAAAAAAAAgD8AAABCAAAAQgAAAAAAAAA/AAAAAAAAAAAAAIA/AAAAAAAAgD8AAIBAAABAQAAAAAAAAAAAAAAAQQAAgEAAAIBAAACAQAAAgEAAAABAAAAAAAAAAAAAAKhBAADAQAAAYEEAABBBAAAgQQAAAAAAAIBAAACAQAAAAAAAAAAAAQAAAAAAAD8AAAA/AAAAAAAAAAAAAJhBAACYQQAAQEAAAEBAAACAPwEBAQAAAKA/zczMPwAAgD8AAIA/AACAPwAAgD8AAAA/AAAAPwAAAD8AAIA/j8J1PY/CdT2PwnU916NwPwAAAAAAAAAAAAAAAAAAAAAK16M9CtejPQrXoz3Xo3A/9ijcPvYo3D4AAAA/AAAAPwAAAAAAAAAAAAAAAAAAAAAK1yM+4XqUPo/C9T5xPQo/uB6FPj0KFz9I4Xo/zczMPrgehT49Chc/SOF6Px+FKz8K1yM9CtcjPQrXIz0AAIA/CtcjPuF6lD6PwvU+AACAPwAAAAAAAAAAAAAAAFyPAj8pXA8+KVwPPilcDz4AAIA/CtejPArXozwK16M8FK4HP1K4nj5SuJ4+UriePgAAgD+F69E+hevRPoXr0T4AAIA/XI8CP1yPAj9cjwI/AACAP7gehT49Chc/SOF6PwAAgD+PwnU+uB4FP65HYT8AAIA/uB6FPj0KFz9I4Xo/AACAP7gehT49Chc/SOF6P83MzD64HoU+PQoXP0jhej8AAIA/j8J1PRSuBz9I4Xo/AACAP7gehT49Chc/SOF6P1K4nj64HoU+PQoXP0jhej/NzEw/uB6FPj0KFz9I4Xo/AACAP/Yo3D72KNw+AAAAPwAAAD/NzMw9zczMPgAAQD8Urkc/zczMPc3MzD4AAEA/AACAP7gehT49Chc/SOF6P83MTD64HoU+PQoXP0jhej8fhSs/uB6FPj0KFz9I4Xo/MzNzP+tROD4yM7M+4noUPwisXD+4HoU+PQoXP0jhej/NzEw/zMxMPoTr0T57FC4/AACAP5ZDiz1e5dA9Uo0XPjXveD+UQws+3CSGPocW2T4AAIA/9igcP/YoHD/2KBw/AACAPwAAgD/2KNw+MzOzPgAAgD9mZmY/MzMzPwAAAAAAAIA/AACAP5qZGT8AAAAAAACAP1yPQj5cj0I+zcxMPgAAgD9SuJ4+UriePjMzsz4AAIA/H4VrPh+Faz4AAIA+AACAPwAAAAAAAAAAAAAAAAAAAAAAAIA/AACAPwAAgD+PwnU9uB6FPj0KFz9I4Xo/MzOzPgAAgD8AAIA/AAAAAGZmZj+4HoU+PQoXP0jhej8AAIA/AACAPwAAgD8AAIA/MzMzP83MTD/NzEw/zcxMP83MTD7NzEw/zcxMP83MTD8zM7M+";
			std::string decodeStyle = Core::Base64::Decode(s_NexusStyleDefault, s_NexusStyleDefault.length());
			memcpy_s(style, sizeof(ImGuiStyle), &decodeStyle[0], decodeStyle.length());
		}
		catch (...)
		{
			Core::LogDebug("UI Context", "Error applying default style.");
		}
	}

	void CStyleMgr::ApplyStyle(EUIStyle aStyle, std::string aValue)
	{
		ImGuiStyle* style = &ImGui::GetStyle();

		switch (aStyle)
		{
			case EUIStyle::User:
			{
				try
				{
					std::string b64_style = this->UserStyle.Get();

					if (b64_style.empty())
					{
						this->ApplyStyle(EUIStyle::Nexus);
						return;
					}
					std::string decodeStyle = Core::Base64::Decode(b64_style, b64_style.length());
					memcpy_s(style, sizeof(ImGuiStyle), &decodeStyle[0], decodeStyle.length());
				}
				catch (...)
				{
					Core::LogWarning("UI Context", "Error applying user style.");
				}
				return;
			}
			case EUIStyle::Nexus:
			{
				try
				{
					std::string b64_style = "AACAPwAAoEAAAKBAAADAQAAAgD8AAMBAAACAQAAAAAAAAAA/AAAAAAAAwEAAAIA/AADAQAAAgD8AAMBAAAAAQAAAwEAAAAAAAADAQAAAgEAAAMBAAACAQAAAwEAAAIBAAAAAAAAAAAAAAABCAADAQAAAQEEAAMBAAAAAQgAAwEAAAIBAAADAQAAAAAAAAAAAAQAAAAAAAD8AAAA/AAAAAAAAAAAAAJhBAACYQQAAQEAAAEBAAACAPwEBAQAAAKA/zczMPwAAgD8AAIA/AACAPwAAgD+rqio/q6oqP6uqKj8AAIA/mZiYPbGwsD3h4OA97+5uP5mYmD2xsLA94eDgPYmICD+ZmJg9sbCwPeHg4D3e3V0/gYAAP4GAAD+BgAA/mpkZPwrXIz9SuB4/H4UrPwAAAABSuB4/mpkZP2ZmJj/NzEw+UrgeP5qZGT9mZiY/AABAPylcDz8pXA8/4XoUPwAAQD+ZmJg9sbCwPeHg4D0AAIA/mZiYPbGwsD3h4OA9AACAP5mYmD2xsLA94eDgPQAAgD+ZmJg9sbCwPeHg4D0AAIA/mZiYPbGwsD3h4OA9AACAPx+F6z5mZuY+16PwPhSuRz8fhSs/H4UrP9ejMD8Urkc/FK5HPxSuRz/NzEw/FK5HP83MTD/NzEw/4XpUPylcTz/NzEw/zcxMP+F6VD9SuJ4+j8J1Pc3MTD0pXI89AACAP1K4Hj+amRk/ZmYmP5qZmT5SuB4/mpkZP2ZmJj+amRk/UrgeP5qZGT9mZiY/ZmZmP+xRuD7sUbg+XI/CPjMzMz/sUbg+7FG4PlyPwj4zM7M+7FG4PuxRuD5cj8I+MzMzPwAAAD8AAAA/AAAAP5qZGT+amRk/mpkZPzMzMz8AAIA/MzMzPzMzMz9mZmY/AACAPwAAAAAAAAAAAAAAAAAAAAApXA8/KVwPP+F6FD8AAIA/j8J1Pc3MTD0pXI89AACAPzMzMz97FC4/16MwP83MzD0zMzM/exQuP9ejMD+amZk+MzMzP3sULj/XozA/9ijcPpf/kD6X/5A+4ZwRPyo6Uj+hZ7M+oWezPkLPJj+9UlY/MzMzP3sULj/D9Sg/KVwPPwAAgD4AAIA/AAAAAAAAgD8zMzM/exQuP8P1KD+PwvU+AACAPgAAgD8AAAAAAACAP3E9ij5xPYo+XI/CPgAAgD9SuJ4+UriePmZm5j4AAIA/uB6FPrgehT4pXI8+AACAPwAAAAAAAAAAAAAAAAAAAAAAAIA/AACAPwAAgD8pXI897FG4PuxRuD6uR2E/zcwMPwAAgD8AAIA/AAAAAGZmZj9mZuY+ZmbmPmZmZj/NzEw/AACAPwAAgD8AAIA/MzMzP83MTD/NzEw/zcxMP83MTD7NzEw+zcxMPs3MTD4zM7M+";
					std::string decodeStyle = Core::Base64::Decode(b64_style, b64_style.length());
					memcpy_s(style, sizeof(ImGuiStyle), &decodeStyle[0], decodeStyle.length());
				}
				catch (...)
				{
					Core::LogWarning("UI Context", "Error applying user style.");
				}
				return;
			}
			case EUIStyle::ImGui_Classic:
			{

				ApplyDefaultStyle();
				ImGui::StyleColorsClassic();
				return;
			}
			case EUIStyle::ImGui_Light:
			{
				ApplyDefaultStyle();
				ImGui::StyleColorsLight();
				return;
			}
			case EUIStyle::ImGui_Dark:
			{
				ApplyDefaultStyle();
				ImGui::StyleColorsDark();
				return;
			}
			case EUIStyle::File:
			{
				std::filesystem::path path = this->Directory / aValue;

				if (std::filesystem::is_directory(path)) { return; }
				if (std::filesystem::file_size(path) == 0) { return; }
				if (!Core::HasExtension(path, L".imstyle180")) { return; }

				ImGuiStyle* style = &ImGui::GetStyle();

				try
				{
					std::ifstream file(path);

					if (file)
					{
						std::string b64_style;
						std::getline(file, b64_style);
						file.close();

						std::string decodeStyle = Core::Base64::Decode(b64_style, b64_style.length());

						if (decodeStyle.size() != sizeof(ImGuiStyle))
						{
							Core::LogWarning("UI Context", "Error applying stylesheet. Not ImGui 1.80 compatible.");
							return;
						}

						memcpy_s(style, sizeof(ImGuiStyle), &decodeStyle[0], decodeStyle.length());
					}
				}
				catch (...)
				{
					Core::LogWarning("UI Context", "Error applying stylesheet.");
				}

				break;
			}
			case EUIStyle::Code:
			{
				std::string decodeStyle = Core::Base64::Decode(aValue, aValue.length());

				if (decodeStyle.size() != sizeof(ImGuiStyle))
				{
					Core::LogWarning("UI Context", "Error applying stylesheet. Not ImGui 1.80 compatible.");
					return;
				}

				memcpy_s(style, sizeof(ImGuiStyle), &decodeStyle[0], decodeStyle.length());
				break;
			}
		}
	}
}
