/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <string>

#include <bitserializer/bit_serializer.h>
#include <bitserializer/convert.h>

int main()
{
	const std::string text = BitSerializer::Convert::To<std::string>(42);
	const int parsed = BitSerializer::Convert::To<int>(text);
	return text == "42" && parsed == 42 ? 0 : 1;
}
