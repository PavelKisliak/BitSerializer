/*******************************************************************************
* Copyright (C) 2020-2026 by Artsiom Marozau, Pavel Kisliak                    *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#pragma once
#include <cassert>
#include <type_traits>

#include "bitserializer/common/text.h"
#include "bitserializer/serialization_detail/archive_base.h"
#include "bitserializer/serialization_detail/errors_handling.h"

// External dependency (Rapid YAML)
#include <c4/substr.hpp>
#include "c4/format.hpp"
// RapidYaml include layout depends on the distribution: some install the
// headers under `ryml/` (for example, vcpkg), while others expose them at the
// include root (Conan and source-based builds such as the Bazel Central
// Registry module). Support both.
// Keep the include lines below unindented: the Conan recipe rewrites the
// RapidYaml includes for both older and newer versions and relies on that form.
#if __has_include("ryml.hpp")
#include "ryml.hpp"
#include "ryml_std.hpp"
#else
#include "ryml/ryml.hpp"
#include "ryml/ryml_std.hpp"
#endif

namespace BitSerializer::Yaml::RapidYaml {
	namespace Detail {

		/**
		 * @brief YAML archive traits (based on RapidYaml).
		 */
		class RapidYamlArchiveTraits  // NOLINT(cppcoreguidelines-special-member-functions)
		{
		public:
			static constexpr ArchiveType archive_type = ArchiveType::Yaml;
			using key_type = std::string;
			using string_view_type = std::string_view;
			using supported_key_types = SupportedKeyTypes<const char*, key_type, string_view_type>;
			using preferred_output_type = std::string;
			static constexpr char path_separator = '/';
			static constexpr bool is_binary = false;

			static constexpr char nullValue[] = "null";
			static constexpr char nullValueAlt[] = "~";

		protected:
			~RapidYamlArchiveTraits() = default;
		};

		// Forward declarations
		template <SerializeMode TMode>
		class RapidYamlObjectScope;

		/**
		 * @brief Converts `std::string_view` to `c4::csubstr`
		 */
		inline c4::csubstr to_csubstr(std::string_view str)
		{
			return { str.data(), str.size() };
		}

		template <std::size_t N>
		inline c4::csubstr to_csubstr(const char (&str)[N])
		{
			return { str, N - 1 };
		}

		/**
		 * @brief RapidYaml v0.16.0 deprecated the legacy tree-building and
		 * serialization operators in favor of the `set_*()` / `save()` methods.
		 */
#if defined(RYML_VERSION_MAJOR) && defined(RYML_VERSION_MINOR) && \
	(RYML_VERSION_MAJOR > 0 || RYML_VERSION_MINOR >= 16)
		/**
		 * @brief Sets the node type to a mapping.
		 */
		inline void SetNodeAsMap(ryml::NodeRef& node)
		{
			node.set_map();
		}

		/**
		 * @brief Sets the node type to a sequence.
		 */
		inline void SetNodeAsSeq(ryml::NodeRef& node)
		{
			node.set_seq();
		}

		/**
		 * @brief Serializes the key and assigns it to the node.
		 */
		template <typename TKey>
		inline void SetNodeKey(ryml::NodeRef& node, const TKey& key)
		{
			node.set_key_serialized(key);
		}

		/**
		 * @brief Serializes the value and assigns it to the node.
		 */
		template <typename TValue>
		inline void SaveNodeValue(ryml::NodeRef& node, const TValue& value)
		{
			node.save(value);
		}
#else
		/**
		 * @brief Sets the node type to a mapping.
		 */
		inline void SetNodeAsMap(ryml::NodeRef& node)
		{
			node |= ryml::MAP;
		}

		/**
		 * @brief Sets the node type to a sequence.
		 */
		inline void SetNodeAsSeq(ryml::NodeRef& node)
		{
			node |= ryml::SEQ;
		}

		/**
		 * @brief Serializes the key and assigns it to the node.
		 */
		template <typename TKey>
		inline void SetNodeKey(ryml::NodeRef& node, const TKey& key)
		{
			node << ryml::key(key);
		}

		/**
		 * @brief Serializes the value and assigns it to the node.
		 */
		template <typename TValue>
		inline void SaveNodeValue(ryml::NodeRef& node, const TValue& value)
		{
			node << value;
		}
#endif

		/**
		 * @brief Base class of YAML scope.
		 */
		class RapidYamlScopeBase : public RapidYamlArchiveTraits
		{
		public:
			using RapidYamlNode = ryml::NodeRef;
			using key_type_view = std::basic_string_view<key_type::value_type>;

			RapidYamlScopeBase() = default;
			RapidYamlScopeBase(const RapidYamlNode& node, RapidYamlScopeBase* parent, key_type_view parentKey) noexcept
				: mNode(node)
				, mParent(parent)
				, mParentKey(parentKey)
			{ }

			RapidYamlScopeBase(const RapidYamlScopeBase&) = delete;
			RapidYamlScopeBase(RapidYamlScopeBase&&) = delete;
			RapidYamlScopeBase& operator=(const RapidYamlScopeBase&) = delete;
			RapidYamlScopeBase& operator=(RapidYamlScopeBase&&) = delete;

			/**
			 * @brief Gets the current path in YAML.
			 */
			[[nodiscard]]
			virtual ArchivePath GetPath() const
			{
				ArchivePath path = mParent == nullptr ? ArchivePath{} : mParent->GetPathForChild();
				// Null data marks a scope without a parent key (root or array-element scope).
				if (mParentKey.data() != nullptr)
				{
					path.AppendKey(Convert::ToString(mParentKey));
				}
				return path;
			}

			/**
			 * @brief Normalizes an absent parent key to a non-null empty view.
			 *
			 * A default-constructed `key_type_view` has null `data()` and denotes an absent key.
			 * A real empty key remains distinguishable as a non-null view with zero size.
			 */
			[[nodiscard]] static key_type_view NormalizeParentKey(key_type_view parentKey) noexcept
			{
				if (parentKey.data() == nullptr)
				{
					static constexpr typename key_type_view::value_type emptyKey[1] = {};
					return { emptyKey };
				}
				return parentKey;
			}

		protected:
			~RapidYamlScopeBase() = default;

			/**
			 * @brief Gets the path for a child scope.
			 *
			 * Array scopes adjust the last index to the active element without changing
			 * the cursor returned by a direct `GetPath()` call.
			 */
			[[nodiscard]]
			virtual ArchivePath GetPathForChild() const
			{
				return GetPath();
			}

			[[nodiscard]] static bool IsNodeValid(const RapidYamlNode& node) noexcept
			{
#if defined RYML_VERSION_MAJOR && RYML_VERSION_MAJOR >= 0 && RYML_VERSION_MINOR >= 7
				return !node.invalid();
#else
				return node.valid();
#endif
			}

			[[nodiscard]] static bool IsNullNode(const RapidYamlNode& node) noexcept
			{
				return (node.is_val() || node.is_keyval()) && IsNullYamlValue(node.val());
			}

			template <typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
			SerializationResult LoadValue(const RapidYamlNode& yamlValue, T& value, const SerializationOptions& serializationOptions)
			{
				if (!yamlValue.is_val() && !yamlValue.is_keyval()) {
					HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
					return SerializationResult::Mismatch;
				}

				if (IsNullYamlValue(yamlValue.val())) {
					return std::is_null_pointer_v<T> ? SerializationResult::Value : SerializationResult::Null;
				}

				const auto str = std::string_view(yamlValue.val().data(), yamlValue.val().size());
				return BitSerializer::Detail::ConvertByPolicy(str, value, serializationOptions.mismatchedTypesPolicy, serializationOptions.overflowNumberPolicy);
			}

			static SerializationResult LoadValue(const RapidYamlNode& yamlValue, string_view_type& value, const SerializationOptions& serializationOptions)
			{
				if (!yamlValue.is_val() && !yamlValue.is_keyval()) {
					HandleMismatchedTypesPolicy(serializationOptions.mismatchedTypesPolicy);
					return SerializationResult::Mismatch;
				}

				if (IsNullYamlValue(yamlValue.val())) {
					return SerializationResult::Null;
				}

				const auto str = yamlValue.val();
				value = string_view_type(str.data(), str.size());
				return SerializationResult::Value;
			}

			template <typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
			static void SaveValue(RapidYamlNode& yamlValue, T& value)
			{
				if constexpr (std::is_null_pointer_v<T>) {
					SaveNodeValue(yamlValue, nullValue);
				} else if constexpr (std::is_same_v<T, bool>) {
					SaveNodeValue(yamlValue, c4::fmt::boolalpha(value));
				} else if constexpr (std::is_floating_point_v<T>) {
					SaveNodeValue(yamlValue, c4::fmt::real(value, std::numeric_limits<T>::max_digits10, c4::RealFormat_e::FTOA_SCIENT));
				} else if constexpr (std::is_same_v<T, char>) {
					// Need to extend size of type for prevent save as character
					SaveNodeValue(yamlValue, static_cast<int16_t>(value));
				} else {
					SaveNodeValue(yamlValue, value);
				}
			}

			static bool IsNullYamlValue(c4::csubstr str) noexcept
			{
				if (str.data() == nullptr) {
					return true;
				}
				const std::string_view value(str.data(), str.size());
				return value == nullValueAlt || Text::EqualIgnoreCase(value, nullValue);
			}

			static void HandleMismatchedTypesPolicy(MismatchedTypesPolicy mismatchedTypesPolicy)
			{
				if (mismatchedTypesPolicy == MismatchedTypesPolicy::ThrowError)
				{
					throw SerializationException(SerializationErrorCode::MismatchedTypes,
						"The type of target field does not match the value being loaded");
				}
			}

			RapidYamlNode mNode;
			RapidYamlScopeBase* mParent = nullptr;
			key_type_view mParentKey;
		};

		/**
		 * @brief YAML scope for serializing arrays (sequential values).
		 */
		template <SerializeMode TMode>
		class RapidYamlArrayScope final : public ArchiveScope<TMode>, public RapidYamlScopeBase
		{
		public:
			RapidYamlArrayScope(const RapidYamlNode& node, SerializationContext& serializationContext, size_t size, RapidYamlScopeBase* parent = nullptr, key_type_view parentKey = {})
				: ArchiveScope<TMode>(serializationContext)
				, RapidYamlScopeBase(node, parent, parentKey)
				, mSize(size)
			{
				assert(mNode.is_seq());
			}

			template <SerializationResult TResult>
			RapidYamlArrayScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext)
				: ArchiveScope<TMode>(serializationContext, unopened)
				, RapidYamlScopeBase()
				, mSize(0)
			{ }

			/**
			 * @brief Returns the estimated number of items to load (for reserving the size of containers).
			 */
			[[nodiscard]]
			size_t GetEstimatedSize() const {
				return mSize;
			}

			/**
			 * @brief Returns `true` when there are no more values to load.
			 */
			[[nodiscard]]
			bool IsEnd() const
			{
				static_assert(TMode == SerializeMode::Load);
				return mIndex == mSize;
			}

			/**
			 * @brief Gets the current path in YAML.
			 */
			[[nodiscard]]
			ArchivePath GetPath() const override
			{
				return BuildPath(mIndex);
			}

			template <typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
			SerializationResult SerializeValue(T& value)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mIndex < GetEstimatedSize()) {
						return LoadValue(LoadNextItem(), value, this->GetOptions());
					}
					return SerializationResult::Absent;
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SaveValue(yamlValue, value);
					mIndex++;
					return SerializationResult::Value;
				}
			}

			SerializationResult SerializeValue(string_view_type& value)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mIndex < GetEstimatedSize()) {
						return LoadValue(LoadNextItem(), value, this->GetOptions());
					}
					return SerializationResult::Absent;
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SaveNodeValue(yamlValue, c4::csubstr(value.data(), value.size()));
					mIndex++;
					return SerializationResult::Value;
				}
			}

			/**
			 * @brief Opens a nested object scope.
			 */
			RapidYamlObjectScope<TMode> OpenObjectScope(size_t)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mIndex < mSize)
					{
						auto yamlValue = LoadNextItem();
						if (yamlValue.is_map())
						{
							return RapidYamlObjectScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), this);
						}
						if (IsNullNode(yamlValue)) {
							return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
						}
						HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
						return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
					}
					return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeAsMap(yamlValue);
					mIndex++;
					return RapidYamlObjectScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), this);
				}
			}

			/**
			 * @brief Opens a nested array scope.
			 */
			RapidYamlArrayScope<TMode> OpenArrayScope(size_t arraySize)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mIndex < mSize)
					{
						auto yamlValue = LoadNextItem();
						if (yamlValue.is_seq())
						{
							return RapidYamlArrayScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), yamlValue.num_children(), this);
						}
						if (IsNullNode(yamlValue)) {
							return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
						}
						HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
						return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
					}
					return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeAsSeq(yamlValue);
					mIndex++;
					return RapidYamlArrayScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), arraySize, this);
				}
			}

		protected:
			/**
			 * @brief Gets the path for the child scope of the current array element.
			 */
			[[nodiscard]]
			ArchivePath GetPathForChild() const override
			{
				return BuildPath(mIndex > 0 ? mIndex - 1 : 0);
			}

		private:
			[[nodiscard]]
			ArchivePath BuildPath(size_t index) const
			{
				ArchivePath path = RapidYamlScopeBase::GetPath();
				path.AppendIndex(index);
				return path;
			}

			auto LoadNextItem()
			{
				static_assert(TMode == SerializeMode::Load);
				if (mIndex < mSize)
				{
					return mNode[mIndex++];
				}
				throw SerializationException(SerializationErrorCode::OutOfRange, "No more items to load");
			}

			size_t mSize;
			size_t mIndex = 0;
		};


		/**
		 * @brief YAML scope for serializing objects (key-value pairs).
		 */
		template <SerializeMode TMode>
		class RapidYamlObjectScope final : public ArchiveScope<TMode>, public RapidYamlScopeBase
		{
		public:
			RapidYamlObjectScope(const RapidYamlNode& node, SerializationContext& serializationContext, RapidYamlScopeBase* parent = nullptr, key_type_view parentKey = {})
				: ArchiveScope<TMode>(serializationContext)
				, RapidYamlScopeBase(node, parent, parentKey)
			{
				assert(mNode.is_map());
			}

			template <SerializationResult TResult>
			RapidYamlObjectScope(ScopeUnopened<TResult> unopened, SerializationContext& serializationContext)
				: ArchiveScope<TMode>(serializationContext, unopened)
				, RapidYamlScopeBase()
			{ }

			/**
			 * @brief Returns the estimated number of items to load (for reserving the size of containers).
			 */
			[[nodiscard]]
			size_t GetEstimatedSize() const {
				return mNode.num_children();
			}

			template <typename TKey>
			[[nodiscard]] static bool AreKeysEqual(c4::csubstr currentKey, TKey&& key) noexcept
			{
				const auto current = std::string_view(currentKey.data(), currentKey.size());
				using TKeyType = std::remove_reference_t<TKey>;
				if constexpr (std::is_array_v<TKeyType> &&
					std::is_same_v<std::remove_cv_t<std::remove_extent_t<TKeyType>>, char>)
				{
					return Text::Equal(current, key);
				}
				else
				{
					return Text::Equal(current, Convert::ToStringView(key));
				}
			}

			template <typename TKey>
			[[nodiscard]] RapidYamlNode FindChild(TKey&& key)
			{
				const auto keyView = to_csubstr(key);
				for (const auto& child : mNode)
				{
					const auto childKey = child.key();
					if (childKey.size() == keyView.size() &&
						AreKeysEqual(childKey, key)) {
						return child;
					}
				}
				return {};
			}

			/**
			 * @brief Enumerates all keys in the current object.
			 *
			 * @tparam TCallback Callback function type.
			 * @param fn Callback to invoke for each key.
			 */
			template <typename TCallback>
			void VisitKeys(const TCallback& fn)
			{
				for (const auto& keyVal : this->mNode)
				{
					const auto key = keyVal.key();
					fn(std::string_view(key.data(), key.size()));
				}
			}

			template <typename TKey, typename T, std::enable_if_t<std::is_fundamental_v<T>, int> = 0>
			SerializationResult SerializeValue(const TKey& key, T& value)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					const auto yamlValue = FindChild(key);
					if (!IsNodeValid(yamlValue)) {
						return SerializationResult::Absent;
					}
					return LoadValue(yamlValue, value, this->GetOptions());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeKey(yamlValue, key);
					SaveValue(yamlValue, value);
					return SerializationResult::Value;
				}
			}

			template <typename TKey>
			SerializationResult SerializeValue(const TKey& key, string_view_type& value)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					const auto yamlValue = FindChild(key);
					if (!IsNodeValid(yamlValue)) {
						return SerializationResult::Absent;
					}
					return LoadValue(yamlValue, value, this->GetOptions());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeKey(yamlValue, key);
					SaveNodeValue(yamlValue, c4::csubstr(value.data(), value.size()));
					return SerializationResult::Value;
				}
			}

			/**
			 * @brief Opens a nested object scope for the specified key.
			 */
			template <typename TKey>
			RapidYamlObjectScope<TMode> OpenObjectScope(const TKey& key, size_t)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					const auto yamlValue = FindChild(key);
					if (!IsNodeValid(yamlValue)) {
						return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
					}
					if (yamlValue.is_map())
					{
						return RapidYamlObjectScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), this, RapidYamlScopeBase::NormalizeParentKey(key));
					}
					if (IsNullNode(yamlValue)) {
						return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
					}
					HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
					return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeKey(yamlValue, key);
					SetNodeAsMap(yamlValue);
					return RapidYamlObjectScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), this, RapidYamlScopeBase::NormalizeParentKey(key));
				}
			}

			/**
			 * @brief Opens a nested array scope for the specified key.
			 */
			template <typename TKey>
			RapidYamlArrayScope<TMode> OpenArrayScope(const TKey& key, size_t)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					const auto yamlValue = FindChild(key);
					if (!IsNodeValid(yamlValue)) {
						return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Absent>{}, ArchiveScope<TMode>::GetContext());
					}
					if (yamlValue.is_seq())
					{
						return RapidYamlArrayScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), yamlValue.num_children(), this, RapidYamlScopeBase::NormalizeParentKey(key));
					}
					if (IsNullNode(yamlValue)) {
						return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
					}
					HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
					return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					auto yamlValue = mNode.append_child();
					SetNodeKey(yamlValue, key);
					SetNodeAsSeq(yamlValue);
					return RapidYamlArrayScope<TMode>(yamlValue, ArchiveScope<TMode>::GetContext(), 0, this, RapidYamlScopeBase::NormalizeParentKey(key));
				}
			}
		};

		/**
		 * @brief YAML root scope for serializing data (can serialize array or object).
		 */
		template <SerializeMode TMode>
		class RapidYamlRootScope final : public ArchiveScope<TMode>, public RapidYamlScopeBase
		{
		public:
			RapidYamlRootScope(const RapidYamlRootScope&) = delete;
			RapidYamlRootScope& operator=(const RapidYamlRootScope&) = delete;
			RapidYamlRootScope(RapidYamlRootScope&&) = delete;
			RapidYamlRootScope& operator=(RapidYamlRootScope&&) = delete;

			RapidYamlRootScope(std::string_view inputStr, SerializationContext& serializationContext)
				: ArchiveScope<TMode>(serializationContext)
			{
				static_assert(TMode == SerializeMode::Load, "BitSerializer. This data type can be used only in 'Load' mode.");
				Parse<c4::yml::Parser>(inputStr);
			}

			RapidYamlRootScope(std::string& outputStr, SerializationContext& serializationContext)
				: ArchiveScope<TMode>(serializationContext)
				, mOutput(&outputStr)
			{
				static_assert(TMode == SerializeMode::Save, "BitSerializer. This data type can be used only in 'Save' mode.");
				mNode = mTree.rootref();
			}

			~RapidYamlRootScope() = default;

			/**
			 * @brief Opens a nested object scope.
			 */
			RapidYamlObjectScope<TMode> OpenObjectScope(size_t)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mNode.is_map())
					{
						return RapidYamlObjectScope<TMode>(mNode, ArchiveScope<TMode>::GetContext());
					}
					if (IsNullNode(mNode)) {
						return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
					}
					HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
					return RapidYamlObjectScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					SetNodeAsMap(mNode);
					return RapidYamlObjectScope<TMode>(mNode, ArchiveScope<TMode>::GetContext());
				}
			}

			/**
			 * @brief Opens a nested array scope.
			 */
			RapidYamlArrayScope<TMode> OpenArrayScope(size_t)
			{
				if constexpr (TMode == SerializeMode::Load)
				{
					if (mNode.is_seq())
					{
						return RapidYamlArrayScope<TMode>(mNode, ArchiveScope<TMode>::GetContext(), mNode.num_children());
					}
					if (IsNullNode(mNode)) {
						return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Null>{}, ArchiveScope<TMode>::GetContext());
					}
					HandleMismatchedTypesPolicy(this->GetContext().GetOptions().mismatchedTypesPolicy);
					return RapidYamlArrayScope<TMode>(ScopeUnopened<SerializationResult::Mismatch>{}, ArchiveScope<TMode>::GetContext());
				}
				else
				{
					SetNodeAsSeq(mNode);
					return RapidYamlArrayScope<TMode>(mNode, ArchiveScope<TMode>::GetContext(), 0);
				}
			}

			void Finalize()
			{
				if constexpr (TMode == SerializeMode::Save)
				{
					if (mOutput)
					{
						*mOutput = ryml::emitrs_yaml<std::string>(mTree);
					}
				}
			}

		private:
			template <typename TParser>
			void Parse(std::string_view inputStr)
			{
#if defined RYML_VERSION_MAJOR && RYML_VERSION_MAJOR >= 0 && RYML_VERSION_MINOR >= 9
				ryml::Callbacks callbacks;
				callbacks.set_error_parse(&RapidYamlRootScope::ErrorCallback);
				c4::yml::EventHandlerTree EventHandlerTree(callbacks);
				TParser parser(&EventHandlerTree);
				mTree = parse_in_arena(&parser, c4::csubstr(inputStr.data(), inputStr.size()));
#elif RYML_VERSION_MAJOR && RYML_VERSION_MAJOR >= 0 && RYML_VERSION_MINOR >= 7
				c4::yml::EventHandlerTree EventHandlerTree(ryml::Callbacks(nullptr, nullptr, nullptr, &RapidYamlRootScope::ErrorCallback));
				TParser parser(&EventHandlerTree);
				mTree = parse_in_arena(&parser, c4::csubstr(inputStr.data(), inputStr.size()));
#else
				TParser parser(ryml::Callbacks(nullptr, nullptr, nullptr, &RapidYamlRootScope::ErrorCallback));
				mTree = parser.parse_in_arena({}, c4::csubstr(inputStr.data(), inputStr.size()));
#endif
				mNode = mTree.rootref();
			}

			static void ErrorCallback(c4::csubstr msg, c4::yml::ErrorDataParse const& errdata, [[maybe_unused]] void* user_dat)
			{
				throw ParsingException({ msg.data(), msg.data() + msg.size() }, errdata.ymlloc.line);
			}

			static void ErrorCallback(const char* msg, size_t length, ryml::Location location, [[maybe_unused]] void* user_data)
			{
				throw ParsingException({ msg, msg + length }, location.line);
			}

			ryml::Tree mTree;
			std::string* mOutput = nullptr;
		};
	}

	/**
	 * @brief RapidYaml archive (based on RapidYaml library).
	 *
	 * Supports load/save from:
	 * - `std::string_view` / `std::string`: UTF-8
	 * - Streams are supported via fallback (reads entire stream into memory)
	 */
	using YamlArchive = ArchiveBase<
		Detail::RapidYamlArchiveTraits,
		Detail::RapidYamlRootScope<SerializeMode::Load>,
		Detail::RapidYamlRootScope<SerializeMode::Save>>;

} // BitSerializer::Yaml::RapidYaml
