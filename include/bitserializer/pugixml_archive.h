/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cassert>
#include <type_traits>
#include <utility>
#include <variant>
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/errors_handling.h"

// External dependency (PugiXml)
#include "pugixml.hpp"

namespace BitSerializer::Xml::PugiXml {
namespace Detail {


/**
 * @brief XML archive traits (based on PugiXml).
 */
struct PugiXmlArchiveTraits  // NOLINT(cppcoreguidelines-special-member-functions)
{
	static constexpr ArchiveType archive_type = ArchiveType::Xml;
	// Key type is related to PugiXml's definition PUGIXML_WCHAR_MODE
#ifdef PUGIXML_WCHAR_MODE
	using key_type = std::wstring;
	using string_view_type = std::basic_string_view<wchar_t>;
#	ifdef PUGIXML_HAS_STRING_VIEW
	using supported_key_types = SupportedKeyTypes<key_type, const wchar_t*, string_view_type>;
#	else
	using supported_key_types = SupportedKeyTypes<key_type, const wchar_t*>;
#	endif
#else
	using key_type = std::string;
	using string_view_type = std::basic_string_view<char>;
#	ifdef PUGIXML_HAS_STRING_VIEW
	using supported_key_types = SupportedKeyTypes<key_type, const char*, string_view_type>;
#	else
	using supported_key_types = SupportedKeyTypes<key_type, const char*>;
#	endif
#endif

	using preferred_output_type = std::string;
	static constexpr char path_separator = '/';
	static constexpr bool is_binary = false;

protected:
	~PugiXmlArchiveTraits() = default;
};

namespace PugiXmlExtensions
{
	inline pugi::xml_node AppendChild(pugi::xml_node& node, const PugiXmlArchiveTraits::key_type& key) {
		return node.append_child(key.c_str());
	}

	inline pugi::xml_node AppendChild(pugi::xml_node& node, const pugi::char_t* key) {
		return node.append_child(key);
	}

	inline pugi::xml_node GetChild(pugi::xml_node& node, const PugiXmlArchiveTraits::key_type& key) {
		return node.child(key.c_str());
	}

	inline pugi::xml_node GetChild(pugi::xml_node& node, const pugi::char_t* key) {
		return node.child(key);
	}

	inline pugi::xml_attribute AppendAttribute(pugi::xml_node& node, const PugiXmlArchiveTraits::key_type& key) {
		return node.append_attribute(key.c_str());
	}

	inline pugi::xml_attribute AppendAttribute(pugi::xml_node& node, const pugi::char_t* key) {
		return node.append_attribute(key);
	}

	inline pugi::xml_attribute GetAttribute(pugi::xml_node& node, const PugiXmlArchiveTraits::key_type& key) {
		return node.attribute(key.c_str());
	}

	inline pugi::xml_attribute GetAttribute(pugi::xml_node& node, const pugi::char_t* key) {
		return node.attribute(key);
	}

#ifdef PUGIXML_HAS_STRING_VIEW
	inline pugi::xml_node AppendChild(pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type key) {
		return node.append_child(key);
	}

	inline pugi::xml_node GetChild(pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type key) {
		return node.child(key);
	}

	inline pugi::xml_attribute AppendAttribute(pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type key) {
		return node.append_attribute(key);
	}

	inline pugi::xml_attribute GetAttribute(pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type key) {
		return node.attribute(key);
	}
#endif

	/**
	 * @brief Adapts a key for use with PugiXml extension functions.
	 *
	 * When PugiXml has `std::basic_string_view` support, the key is converted to a string view up front
	 * (avoids `strlen` for string literals); otherwise the key is passed through unchanged.
	 */
	template <typename TKey>
	[[nodiscard]] inline decltype(auto) ToKeyView(TKey&& key) noexcept
	{
#ifdef PUGIXML_HAS_STRING_VIEW
		return Convert::ToStringView(key);
#else
		return std::forward<TKey>(key);
#endif
	}

	/**
	 * @brief Converts a PugiXml text to `std::string` for use in error messages.
	 *
	 * Never throws on malformed input; invalid UTF sequences are replaced with an error mark.
	 */
	[[nodiscard]] inline std::string ToNarrowString(const pugi::char_t* text)
	{
		if (text == nullptr) {
			return {};
		}
		std::string result;
		Convert::Utf::Transcode(std::basic_string_view<pugi::char_t>(text), result,
			Convert::Utf::UtfEncodingErrorPolicy::Skip);
		return result;
	}

	inline void HandleMismatchedTypesPolicy(MismatchedTypesPolicy mismatchedTypesPolicy);

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
	SerializationResult LoadValue(const pugi::xml_node& node, T& value, const SerializationOptions& serializationOptions)
	{
		if (const pugi::char_t* strValue = node.text().as_string(nullptr))
		{
			try
			{
				value = Convert::To<T>(strValue);
				return SerializationResult::Value;
			}
			catch (const std::out_of_range&)
			{
				if (serializationOptions.overflowNumberPolicy == OverflowNumberPolicy::ThrowError)
				{
					throw SerializationException(SerializationErrorCode::Overflow,
						std::string("The size of target field is not sufficient to deserialize number: ") + PugiXmlExtensions::ToNarrowString(strValue));
				}
			}
			catch (...)
			{
				if (serializationOptions.mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
				{
					throw SerializationException(SerializationErrorCode::MismatchedTypes,
						std::string("The type of target field does not match the value being loaded: ") + PugiXmlExtensions::ToNarrowString(strValue));
				}
			}
			return SerializationResult::Skipped;
		}

		if (node.first_child().type() == pugi::node_element)
		{
			HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
			return SerializationResult::Skipped;
		}
		return SerializationResult::Null;
	}

	inline SerializationResult LoadValue(const pugi::xml_node& node, std::nullptr_t&, const SerializationOptions& serializationOptions)
	{
		const auto firstChildType = node.first_child().type();
		if (firstChildType == pugi::node_null) {
			return SerializationResult::Value;
		}
		HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
		return SerializationResult::Skipped;
	}

	inline SerializationResult LoadValue(const pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type& value, const SerializationOptions& serializationOptions)
	{
		if (const pugi::char_t* strValue = node.text().as_string(nullptr))
		{
			value = strValue;
			return SerializationResult::Value;
		}
		if (node.first_child().type() == pugi::node_element)
		{
			HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
			return SerializationResult::Skipped;
		}
		return SerializationResult::Null;
	}

	template <typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
	void SaveValue(const pugi::xml_node& node, const T& value) {
		node.text().set(value);
	}

	inline void SaveValue(const pugi::xml_node&, const std::nullptr_t&) {}

	inline void SaveValue(const pugi::xml_node& node, const pugi::char_t* value) {
		node.text().set(value);
	}

	inline void SaveValue(const pugi::xml_node& node, PugiXmlArchiveTraits::string_view_type& value)
	{
		node.text().set(value.data(), value.size());
	}

	[[nodiscard]] inline std::string GetPath(const pugi::xml_node& node)
	{
#ifdef PUGIXML_WCHAR_MODE
		return Convert::ToString(node.path());
#else
		return node.path();
#endif
	}

	inline void HandleMismatchedTypesPolicy(MismatchedTypesPolicy mismatchedTypesPolicy)
	{
		if (mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
		{
			throw SerializationException(SerializationErrorCode::MismatchedTypes,
				"The type of target field does not match the value being loaded");
		}
	}
}


// Forward declarations
template <SerializeMode TMode>
class PugiXmlObjectScope;

/**
 * @brief XML scope for serializing arrays (sequential values).
 */
template <SerializeMode TMode>
class PugiXmlArrayScope final : public ArchiveScope<TMode>, public PugiXmlArchiveTraits
{
public:
	explicit PugiXmlArrayScope(const pugi::xml_node& node, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mNode(node)
		, mValueIt(mNode.begin())
	{ }

	template <SerializationResult TResult>
	PugiXmlArrayScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext, unopened)
		, mValueIt(mNode.begin())
	{ }

	/**
	 * @brief Gets the current path in XML.
	 */
	[[nodiscard]] std::string GetPath() const {
		return PugiXmlExtensions::GetPath(mNode);
	}

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] size_t GetEstimatedSize() const {
		return std::distance(mNode.begin(), mNode.end());
	}

	/**
	 * @brief Returns `true` when there are no more values to load.
	 */
	[[nodiscard]]
	bool IsEnd() const
	{
		static_assert(TMode == SerializeMode::Load);
		return mValueIt == mNode.end();
	}

	template<typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>
		|| std::is_same_v<T, string_view_type>, int> = 0>
	SerializationResult SerializeValue(T& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			return PugiXmlExtensions::LoadValue(LoadNextItem(), value, this->GetOptions());
		}
		else
		{
			auto child = mNode.append_child(PUGIXML_TEXT("value"));
			if (!child.empty())
			{
				PugiXmlExtensions::SaveValue(child, value);
				return SerializationResult::Value;
			}
			return SerializationResult::Skipped;
		}
	}

	PugiXmlArrayScope<TMode> OpenArrayScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto xmlNode = LoadNextItem())
			{
				const auto firstChildType = xmlNode.first_child().type();
				if (firstChildType == pugi::node_element) {
					return PugiXmlArrayScope<TMode>(xmlNode, ArchiveScope<TMode>::GetContext());
				}
				if (firstChildType == pugi::node_null) {
					return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = mNode.append_child(PUGIXML_TEXT("array"));
			return node.empty()
				? PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

	PugiXmlObjectScope<TMode> OpenObjectScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto xmlNode = LoadNextItem())
			{
				const auto firstChildType = xmlNode.first_child().type();
				if (firstChildType == pugi::node_element) {
					return PugiXmlObjectScope<TMode>(xmlNode, ArchiveScope<TMode>::GetContext());
				}
				if (firstChildType == pugi::node_null) {
					return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = mNode.append_child(PUGIXML_TEXT("object"));
			return node.empty()
				? PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlObjectScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

protected:
	pugi::xml_node LoadNextItem()
	{
		static_assert(TMode == SerializeMode::Load);
		if (mValueIt != mNode.end())
		{
			auto xmlNode = *mValueIt;
			++mValueIt;
			return xmlNode;
		}
		throw SerializationException(SerializationErrorCode::OutOfRange, "No more items to load");
	}

	pugi::xml_node mNode;
	pugi::xml_node_iterator mValueIt;
};


/**
 * @brief XML scope for serializing attributes (key-value pairs represented as XML attributes on the XML node).
 */
template <SerializeMode TMode>
class PugiXmlAttributeScope final : public ArchiveScope<TMode>, public PugiXmlArchiveTraits
{
public:
	explicit PugiXmlAttributeScope(const pugi::xml_node& node, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mNode(node)
	{
		assert(mNode.type() == pugi::node_element);
	}

	/**
	 * @brief Gets the current path in XML.
	 */
	[[nodiscard]] std::string GetPath() const {
		return PugiXmlExtensions::GetPath(mNode);
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto attr = PugiXmlExtensions::GetAttribute(mNode, PugiXmlExtensions::ToKeyView(key));
			if (attr.empty()) {
				return SerializationResult::Absent;
			}

			if constexpr (std::is_same_v<T, bool>) {
				value = attr.as_bool();
			}
			else if constexpr (std::is_integral_v<T>)
			{
				if constexpr (std::is_same_v<T, int64_t>) {
					value = attr.as_llong();
				}
				else if constexpr (std::is_same_v<T, uint64_t>) {
					value = attr.as_ullong();
				}
				else if constexpr (std::is_unsigned_v<T>) {
					value = static_cast<T>(attr.as_uint());
				}
				else {
					value = static_cast<T>(attr.as_int());
				}
			}
			else if constexpr (std::is_floating_point_v<T>)
			{
				if constexpr (std::is_same_v<T, float>) {
					value = attr.as_float();
				}
				else if constexpr (std::is_same_v<T, double>) {
					value = attr.as_double();
				}
			}
			return SerializationResult::Value;
		}
		else
		{
			auto attr = PugiXmlExtensions::AppendAttribute(mNode, PugiXmlExtensions::ToKeyView(key));
			if (attr.empty()) {
				return SerializationResult::Skipped;
			}
			if constexpr (!std::is_null_pointer_v<T>) {
				attr.set_value(value);
			}
			return SerializationResult::Value;
		}
	}

	template <typename TKey>
	SerializationResult SerializeValue(TKey&& key, string_view_type& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto attr = PugiXmlExtensions::GetAttribute(mNode, PugiXmlExtensions::ToKeyView(key));
			if (attr.empty()) {
				return SerializationResult::Absent;
			}

			value = attr.as_string();
			return SerializationResult::Value;
		}
		else
		{
			auto attr = PugiXmlExtensions::AppendAttribute(mNode, PugiXmlExtensions::ToKeyView(key));
			if (attr.empty()) {
				return SerializationResult::Skipped;
			}

			attr.set_value(value.data(), value.size());
			return SerializationResult::Value;
		}
	}

protected:
	pugi::xml_node mNode;
};


/**
 * @brief XML scope for serializing objects (key-value pairs represented as child nodes).
 */
template <SerializeMode TMode>
class PugiXmlObjectScope final : public ArchiveScope<TMode>, public PugiXmlArchiveTraits
{
public:
	explicit PugiXmlObjectScope(const pugi::xml_node& node, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mNode(node)
	{
		assert(mNode.type() == pugi::node_element);
	}

	template <SerializationResult TResult>
	PugiXmlObjectScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext, unopened)
	{ }

	/**
	 * @brief Returns the estimated number of items to load (for reserving the size of containers).
	 */
	[[nodiscard]] size_t GetEstimatedSize() const {
		return std::distance(mNode.begin(), mNode.end());
	}

	/**
	 * @brief Enumerates all keys in the current object.
	 *
	 * @tparam TCallback Callback function type.
	 * @param fn Callback to invoke for each key.
	 */
	template <typename TCallback>
	void VisitKeys(TCallback&& fn)
	{
		for (auto& keyVal : this->mNode) {
			fn(keyVal.name());
		}
	}

	/**
	 * @brief Gets the current path in XML.
	 */
	[[nodiscard]] std::string GetPath() const {
		return PugiXmlExtensions::GetPath(mNode);
	}

	template <typename TKey, typename T, std::enable_if_t<std::is_arithmetic_v<T> || std::is_null_pointer_v<T>
		|| std::is_same_v<T, string_view_type>, int> = 0>
	SerializationResult SerializeValue(TKey&& key, T& value)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			auto child = PugiXmlExtensions::GetChild(mNode, PugiXmlExtensions::ToKeyView(key));
			if (child.empty()) {
				return SerializationResult::Absent;
			}
			return PugiXmlExtensions::LoadValue(child, value, this->GetOptions());
		}
		else
		{
			auto child = PugiXmlExtensions::AppendChild(mNode, PugiXmlExtensions::ToKeyView(key));
			if (child.empty()) {
				return SerializationResult::Skipped;
			}
			PugiXmlExtensions::SaveValue(child, value);
			return SerializationResult::Value;
		}
	}

	template <typename TKey>
	PugiXmlObjectScope<TMode> OpenObjectScope(TKey&& key, size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto child = PugiXmlExtensions::GetChild(mNode, PugiXmlExtensions::ToKeyView(key)))
			{
				const auto firstChildType = child.first_child().type();
				if (firstChildType == pugi::node_element) {
					return PugiXmlObjectScope<TMode>(child, ArchiveScope<TMode>::GetContext());
				}
				if (firstChildType == pugi::node_null) {
					return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto child = PugiXmlExtensions::AppendChild(mNode, PugiXmlExtensions::ToKeyView(key));
			return child.empty()
				? PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlObjectScope<TMode>(child, ArchiveScope<TMode>::GetContext());
		}
	}

	template <typename TKey>
	PugiXmlArrayScope<TMode> OpenArrayScope(TKey&& key, size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto node = PugiXmlExtensions::GetChild(mNode, PugiXmlExtensions::ToKeyView(key)))
			{
				const auto firstChildType = node.first_child().type();
				if (firstChildType == pugi::node_element) {
					return PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
				}
				if (firstChildType == pugi::node_null) {
					return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = PugiXmlExtensions::AppendChild(mNode, PugiXmlExtensions::ToKeyView(key));
			return node.empty()
				? PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

	PugiXmlAttributeScope<TMode> OpenAttributeScope()
	{
		return PugiXmlAttributeScope<TMode>(mNode, ArchiveScope<TMode>::GetContext());
	}

protected:
	pugi::xml_node mNode;
};


/**
 * @brief XML root scope for serializing data (can serialize array or object with/without key).
 */
template <SerializeMode TMode>
class PugiXmlRootScope final : public ArchiveScope<TMode>, public PugiXmlArchiveTraits
{
public:
	PugiXmlRootScope(const std::string_view& inputStr, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mOutput(nullptr)
	{
		static_assert(TMode == SerializeMode::Load, "BitSerializer. This data type can be used only in 'Load' mode.");
		const auto result = mRootXml.load_buffer(inputStr.data(), inputStr.size(), pugi::parse_default, pugi::encoding_utf8);
		if (!result) {
			throw ParsingException(result.description(), 0, result.offset);
		}
	}

	PugiXmlRootScope(std::string& outputStr, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mOutput(&outputStr)
	{
		static_assert(TMode == SerializeMode::Save, "BitSerializer. This data type can be used only in 'Save' mode.");
	}

	PugiXmlRootScope(std::istream& inputStream, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mOutput(nullptr)
	{
		static_assert(TMode == SerializeMode::Load, "BitSerializer. This data type can be used only in 'Load' mode.");
		const auto result = mRootXml.load(inputStream);
		if (!result) {
			throw ParsingException(result.description(), 0, result.offset);
		}
	}

	PugiXmlRootScope(std::ostream& outputStream, SerializationContext& serializationContext)
		: ArchiveScope<TMode>(serializationContext)
		, mOutput(&outputStream)
	{
		static_assert(TMode == SerializeMode::Save, "BitSerializer. This data type can be used only in 'Save' mode.");
	}

	/**
	 * @brief Gets the current path in XML.
	 */
	[[nodiscard]] std::string GetPath() const {
		return PugiXmlExtensions::GetPath(mRootXml);
	}

	PugiXmlArrayScope<TMode> OpenArrayScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto childNode = mRootXml.first_child())
			{
				if (childNode.type() == pugi::node_element)
				{
					return PugiXmlArrayScope<TMode>(childNode, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = mRootXml.append_child(PUGIXML_TEXT("array"));
			return node.empty()
				? PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

	template <typename TKey>
	PugiXmlArrayScope<TMode> OpenArrayScope(TKey&& key, size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto node = PugiXmlExtensions::GetChild(mRootXml, PugiXmlExtensions::ToKeyView(key)))
			{
				if (node.type() == pugi::node_element)
				{
					return PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
				}
				PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = PugiXmlExtensions::AppendChild(mRootXml, PugiXmlExtensions::ToKeyView(key));
			return node.empty()
				? PugiXmlArrayScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlArrayScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

	PugiXmlObjectScope<TMode> OpenObjectScope(size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto node = mRootXml.first_child())
			{
				if (node.type() == pugi::node_element)
				{
					return PugiXmlObjectScope<TMode>(node, ArchiveScope<TMode>::GetContext());
				}
				// NULL value from the source XML is excluded from MismatchedTypesPolicy processing
				if (node.type() != pugi::node_null)
				{
					PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				}
				if (node.type() == pugi::node_null) {
					return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto node = mRootXml.append_child(PUGIXML_TEXT("root"));
			return node.empty()
				? PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlObjectScope<TMode>(node, ArchiveScope<TMode>::GetContext());
		}
	}

	template <typename TKey>
	PugiXmlObjectScope<TMode> OpenObjectScope(TKey&& key, size_t)
	{
		if constexpr (TMode == SerializeMode::Load)
		{
			if (auto child = PugiXmlExtensions::GetChild(mRootXml, PugiXmlExtensions::ToKeyView(key)))
			{
				if (child.type() == pugi::node_element)
				{
					return PugiXmlObjectScope<TMode>(child, ArchiveScope<TMode>::GetContext());
				}
				// NULL value from the source XML is excluded from MismatchedTypesPolicy processing
				if (child.type() != pugi::node_null)
				{
					PugiXmlExtensions::HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
				}
				if (child.type() == pugi::node_null) {
					return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
				}
				return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext());
			}
			return PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
		}
		else
		{
			auto child = PugiXmlExtensions::AppendChild(mRootXml, PugiXmlExtensions::ToKeyView(key));
			return child.empty()
				? PugiXmlObjectScope<TMode>(ScopeUnopened<SerializationResult::Skipped>{}, ArchiveScope<TMode>::GetContext())
				: PugiXmlObjectScope<TMode>(child, ArchiveScope<TMode>::GetContext());
		}
	}

	void Finalize()
	{
		if constexpr (TMode == SerializeMode::Save)
		{
			std::visit([this](auto&& arg)
			{
				using T = std::decay_t<decltype(arg)>;

				auto& options = ArchiveScope<TMode>::GetOptions();
				unsigned int flags = options.formatOptions.enableFormat ? pugi::format_indent : pugi::format_raw;
				const pugi::string_t indent(options.formatOptions.paddingCharNum, options.formatOptions.paddingChar);
				assert(!options.formatOptions.enableFormat || !indent.empty());

				if constexpr (std::is_same_v<T, std::string*>)
				{
					XmlStringWriter xmlStringWriter(*arg);
					mRootXml.save(xmlStringWriter, indent.c_str(), flags, pugi::encoding_utf8);
				}
				else if constexpr (std::is_same_v<T, std::ostream*>)
				{
					flags |= options.streamOptions.writeBom ? pugi::format_write_bom : 0;
					mRootXml.save(*arg, indent.c_str(), flags, ToPugiUtfType(options.streamOptions.encoding));
				}
			}, mOutput);
			mOutput = nullptr;
		}
	}

private:
	static pugi::xml_encoding ToPugiUtfType(const Convert::Utf::UtfType utfType)
	{
		switch (utfType)
		{
		case Convert::Utf::UtfType::Utf8:
			return pugi::xml_encoding::encoding_utf8;
		case Convert::Utf::UtfType::Utf16le:
			return pugi::xml_encoding::encoding_utf16_le;
		case Convert::Utf::UtfType::Utf16be:
			return pugi::xml_encoding::encoding_utf16_be;
		case Convert::Utf::UtfType::Utf32le:
			return pugi::xml_encoding::encoding_utf32_le;
		case Convert::Utf::UtfType::Utf32be:
			return pugi::xml_encoding::encoding_utf32_be;
		default:
			const auto strEncodingType = Convert::TryTo<std::string>(utfType);
			throw SerializationException(SerializationErrorCode::UnsupportedEncoding,
				"The archive does not support encoding: " +
				(strEncodingType.has_value() ? strEncodingType.value() : std::to_string(static_cast<int>(utfType))));
		}
	}

	class XmlStringWriter : public pugi::xml_writer
	{
	public:
		XmlStringWriter(std::string& outputStr)
			: mOutputString(outputStr)
		{ }

		void write(const void* data, size_t size) override
		{
			// The document is always saved to a string with UTF-8 encoding, so the writer receives char data
			// even when PugiXml is compiled in wide-character mode
			mOutputString.append(static_cast<const char*>(data), size);
		}

	private:
		std::string& mOutputString;
	};

	pugi::xml_document mRootXml;
	std::variant<std::nullptr_t, std::string*, std::ostream*> mOutput;
};

}


/**
 * @brief XML archive based on PugiXml library.
 *
 * Supports load/save from:
 * - `std::string`: UTF-8
 * - `std::istream`, `std::ostream`: UTF-8, UTF-16LE, UTF-16BE, UTF-32LE, UTF-32BE
 */
using XmlArchive = ArchiveBase<
	Detail::PugiXmlArchiveTraits,
	Detail::PugiXmlRootScope<SerializeMode::Load>,
	Detail::PugiXmlRootScope<SerializeMode::Save>>;

} // namespace BitSerializer::Xml::PugiXml
