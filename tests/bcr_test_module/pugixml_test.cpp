/*******************************************************************************
* Copyright (C) 2018-2026 by Pavel Kisliak                                     *
* This file is part of BitSerializer library, licensed under the MIT license.  *
*******************************************************************************/
#include <bitserializer/pugixml_archive.h>
#include "consumer_test.h"

int main()
{
	return BcrTest::RoundTripArray<BitSerializer::Xml::PugiXml::XmlArchive>();
}
