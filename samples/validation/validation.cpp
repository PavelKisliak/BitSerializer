#include <iostream>
#include "bitserializer/bit_serializer.h"
#include "bitserializer/json_archive.h"

using namespace BitSerializer;
using JsonArchive = BitSerializer::Json::JsonArchive;

class UserModel
{
public:
	template <class TArchive>
	void Serialize(TArchive& archive)
	{
		archive << KeyValue("Id", mId, Required());
		archive << KeyValue("Age", mAge, Required("Age is required"), Validate::Range(0, 150, "Age must be between 0 and 150 (inclusive)"));
		archive << KeyValue("FirstName", mFirstName, Required(), Validate::MaxSize(16));
		archive << KeyValue("LastName", mLastName, Required(), Validate::MaxSize(16));
		archive << KeyValue("Email", mEmail, Required(), Validate::Email());
		// Custom validation with lambda
		archive << KeyValue("NickName", mNickName, [](const std::string& value, SerializationResult result) -> std::optional<std::string>
		{
			// Loaded string should contain text without spaces
			if (result != SerializationResult::Value || value.find_first_of(' ') == std::string::npos) {
				return std::nullopt;
			}
			return "Nickname must not contain spaces";
		});
	}

private:
	uint64_t mId = 0;
	uint16_t mAge = 0;
	std::string mFirstName;
	std::string mLastName;
	std::string mEmail;
	std::string mNickName;
};

int main()	// NOLINT(bugprone-exception-escape)
{
	UserModel user;
	const char* json = R"({ "Id": 12420, "Age": 500, "FirstName": "John Smith-Cotatonovich", "NickName": "Smith 2000", "Email": "smith 2000@mail.com" })";
	try
	{
		BitSerializer::LoadObject<JsonArchive>(user, json);
	}
	catch (BitSerializer::ValidationException& ex)
	{
		const auto& validationErrors = ex.GetValidationErrors();
		std::cout << "Validation errors: " << std::endl;
		for (const auto& keyErrors : validationErrors)
		{
			std::cout << "Path: " << keyErrors.first << std::endl;
			for (const auto& err : keyErrors.second)
			{
				std::cout << "\t" << err << std::endl;
			}
		}
	}
	catch (std::exception& ex)
	{
		std::cout << ex.what();
	}

	return EXIT_SUCCESS;
}
