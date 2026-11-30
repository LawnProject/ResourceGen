#pragma once

#include "ResourceManifest.h"
#include <filesystem>
#include <fstream>
#include <fmt/format.h>

class ResourceSourceGen
{
public:
	ResourceSourceGen() {}
	~ResourceSourceGen() {}

	// Writes <base path>.cpp and <base path>.h.
	static bool WriteFiles(const ResourceManifest& theManifest, const std::string& theBasePath)
	{
		const std::string aName = std::filesystem::path(theBasePath).filename().string();
		std::ofstream aSource(theBasePath + ".cpp", std::ios::binary);
		aSource << GenerateSourceFile(theManifest, theManifest.mHeaderPath, theManifest.mManagerPath);
		std::ofstream aHeader(theBasePath + ".h", std::ios::binary);
		aHeader << GenerateHeaderFile(theManifest, aName);
		return aSource.flush().good() && aHeader.flush().good();
	}

	static std::string GenerateSourceFile(const ResourceManifest& theManifest, const std::string& theFilename, const std::string& theManagerPath)
	{
		std::string aSrcOutput;

		aSrcOutput += fmt::format("#include {}\n", theFilename.c_str());
		aSrcOutput += fmt::format("#include {}\n", theManagerPath.c_str());
		aSrcOutput += "using namespace Sexy;\n\n";
		aSrcOutput += "#pragma warning(disable:4311 4312)\n\n";
		aSrcOutput += "static bool gNeedRecalcVariableToIdMap = false;\n\n";

		// ExtractResourcesByName
		aSrcOutput += fmt::format("bool Sexy::{}ExtractResourcesByName(ResourceManager * theManager, const char* theName)\n{{\n", theManifest.mFunctionPrefix);
		bool aCanGenerateElse = false;
		for (auto group : theManifest.mGroupMap)
		{
			if (aCanGenerateElse)
				aSrcOutput += fmt::format("\telse if (strcmp(theName,\"{}\")==0) return {}Extract{}Resources(theManager);\n", group.first.c_str(), theManifest.mFunctionPrefix.c_str(), group.first.c_str());
			else
				aSrcOutput += fmt::format("\tif (strcmp(theName,\"{}\")==0) return {}Extract{}Resources(theManager);\n", group.first.c_str(), theManifest.mFunctionPrefix.c_str(), group.first.c_str());
			aCanGenerateElse = true;
		}

		aSrcOutput += "\treturn false;\n}\n\n";

		// GetIdByStringId

		aSrcOutput += fmt::format("Sexy::{}ResourceId Sexy::{}GetIdByStringId(const char *theStringId)\n{{\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\ttypedef std::map<std::string,int> MyMap;\n";
		aSrcOutput += "\tstatic MyMap aMap;\n";
		aSrcOutput += "\tif(aMap.empty())\n\t{\n";
		aSrcOutput += fmt::format("\t\tfor(int i=0; i<{}RESOURCE_ID_MAX; i++)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += fmt::format("\t\t\taMap[{}GetStringIdById(i)] = i;\n\t}}\n\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\tMyMap::iterator anItr = aMap.find(theStringId);\n";
		aSrcOutput += "\tif (anItr == aMap.end())\n";
		aSrcOutput += fmt::format("\t\treturn {}RESOURCE_ID_MAX;\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\telse\n";
		aSrcOutput += fmt::format("\t\treturn ({}ResourceId) anItr->second;\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "}\n\n";

		for (auto group : theManifest.mGroupMap)
		{
			aSrcOutput += fmt::format("// {} Resources\n", group.first.c_str());
			DefaultSettings* aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				std::string aTypeStr;
				switch (res.second->mType)
				{
					case ResourceSubType::TYPE_IMAGE:
						aTypeStr = "Image*";
						break;
					case ResourceSubType::TYPE_FONT:
						aTypeStr = "Font*";
						break;
					case ResourceSubType::TYPE_SOUND:
						aTypeStr = "int";
						break;
					case ResourceSubType::TYPE_DEFAULT_SETTINGS:
						aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
						continue;
					default:
						continue;
				}
				if (aLastSettings != nullptr)
					aSrcOutput += fmt::format("{} Sexy::{};\n", aTypeStr.c_str(), (aLastSettings->mIDPrefix + res.second->mID).c_str());
				else
					aSrcOutput += fmt::format("{} Sexy::{};\n", aTypeStr.c_str(), res.second->mID.c_str());

			}
			aSrcOutput += "\n";

			aSrcOutput += fmt::format("bool Sexy::{}Extract{}Resources(ResourceManager *theManager)\n", theManifest.mFunctionPrefix.c_str(), group.first.c_str());
			aSrcOutput += "{\n";
			aSrcOutput += "\tgNeedRecalcVariableToIdMap = true;\n\n";
			aSrcOutput += "\tResourceManager &aMgr = *theManager;\n";
			aSrcOutput += "\ttry\n";
			aSrcOutput += "\t{\n";
			aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				std::string aMethodName;
				switch (res.second->mType)
				{
					case ResourceSubType::TYPE_IMAGE: aMethodName = "GetImageThrow"; break;
					case ResourceSubType::TYPE_SOUND: aMethodName = "GetSoundThrow"; break;
					case ResourceSubType::TYPE_FONT: aMethodName = "GetFontThrow"; break;
					case ResourceSubType::TYPE_DEFAULT_SETTINGS:
						aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
						continue;
					case ResourceSubType::TYPE_NONE:
						// Tree-only marker; never stored as a resource, nothing to load.
						continue;
				}

				if (aLastSettings == nullptr)
					aSrcOutput += fmt::format("\t\t{} = aMgr.{}(\"{}\");\n", res.second->mID, aMethodName.c_str(), res.second->mID.c_str());
				else
					aSrcOutput += fmt::format("\t\t{} = aMgr.{}(\"{}\");\n", (aLastSettings->mIDPrefix + res.second->mID).c_str(), aMethodName.c_str(), (aLastSettings->mIDPrefix + res.second->mID).c_str());
			}
			aSrcOutput += "\t}\n";
			aSrcOutput += "\tcatch(ResourceManagerException&)\n";
			aSrcOutput += "\t{\n";
			aSrcOutput += "\t\treturn false;\n";
			aSrcOutput += "\t}\n";
			aSrcOutput += "\treturn true;\n";
			aSrcOutput += "}\n\n";

		}

		// gResources

		aSrcOutput += "static void* gResources[] =\n";
		aSrcOutput += "{\n";

		for (auto group : theManifest.mGroupMap)
		{
			DefaultSettings* aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				if (res.second->mType == ResourceSubType::TYPE_DEFAULT_SETTINGS)
				{
					aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
					continue;
				}
				if (aLastSettings == nullptr)
					aSrcOutput += fmt::format("\t&{},\n", res.second->mID.c_str());
				else
					aSrcOutput += fmt::format("\t&{}{},\n", aLastSettings->mIDPrefix.c_str(), res.second->mID.c_str());

			}
		}
		aSrcOutput += "\tnullptr\n";
		aSrcOutput += "};\n\n";

		// LoadImageById

		aSrcOutput += fmt::format("Image* Sexy::{}LoadImageById(ResourceManager *theManager, int theId)\n{{\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += fmt::format("\treturn (*((Image**)gResources[theId]) = theManager->LoadImage({}GetStringIdById(theId)));\n}}\n\n", theManifest.mFunctionPrefix.c_str());

		// ReplaceImageById

		aSrcOutput += fmt::format("void Sexy::{}ReplaceImageById(ResourceManager *theManager, int theId, Image *theImage)\n{{\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += fmt::format("\ttheManager->ReplaceImage({}GetStringIdById(theId),theImage);\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\t * (Image**)gResources[theId] = theImage; \n}\n\n";

		// GetImageById

		aSrcOutput += fmt::format("Image* Sexy::{}GetImageById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(Image**)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetFontById

		aSrcOutput += fmt::format("Font* Sexy::{}GetFontById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(Font**)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetSoundById

		aSrcOutput += fmt::format("int Sexy::{}GetSoundById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(int*)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetImageRefById

		aSrcOutput += fmt::format("Image*& Sexy::{}GetImageRefById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(Image**)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetFontRefById

		aSrcOutput += fmt::format("Font*& Sexy::{}GetFontRefById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(Font**)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetSoundRefById

		aSrcOutput += fmt::format("int& Sexy::{}GetSoundRefById(int theId)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\treturn *(int*)gResources[theId];\n";
		aSrcOutput += "}\n\n";

		// GetIdByVariable

		aSrcOutput += fmt::format("static Sexy::{}ResourceId {}GetIdByVariable(const void *theVariable)\n{{\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\ttypedef std::map<int,int> MyMap;";
		aSrcOutput += "\tstatic MyMap aMap;\n";
		aSrcOutput += "\tif(gNeedRecalcVariableToIdMap)\n\t{\n";
		aSrcOutput += "\t\tgNeedRecalcVariableToIdMap = false;\n";
		aSrcOutput += "\t\taMap.clear();\n";
		aSrcOutput += fmt::format("\t\tfor(int i=0; i<{}RESOURCE_ID_MAX; i++)\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\t\t\taMap[*(int*)gResources[i]] = i;\n\t}\n\n";
		aSrcOutput += "\tMyMap::iterator anItr = aMap.find((int)(uintptr_t)theVariable);\n";
		aSrcOutput += "\tif (anItr == aMap.end())\n";
		aSrcOutput += fmt::format("\t\treturn {}RESOURCE_ID_MAX;\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "\telse\n";
		aSrcOutput += fmt::format("\t\treturn ({}ResourceId) anItr->second;\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "}\n\n";

		// GetIdByImage

		aSrcOutput += fmt::format("Sexy::{}ResourceId Sexy::{}GetIdByImage(Image *theImage)\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += fmt::format("\treturn {}GetIdByVariable(theImage);\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "}\n\n";

		// GetIdByFont

		aSrcOutput += fmt::format("Sexy::{}ResourceId Sexy::{}GetIdByFont(Font *theFont)\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += fmt::format("\treturn {}GetIdByVariable(theFont);\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "}\n\n";

		// GetIdBySound

		aSrcOutput += fmt::format("Sexy::{}ResourceId Sexy::{}GetIdBySound(int theSound)\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += fmt::format("\treturn {}GetIdByVariable((void*)theSound);\n", theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "}\n\n";

		// GetStringIdById

		aSrcOutput += fmt::format("const char* Sexy::{}GetStringIdById(int theId)\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aSrcOutput += "{\n";
		aSrcOutput += "\tswitch(theId)\n";
		aSrcOutput += "\t{\n";

		for (auto group : theManifest.mGroupMap)
		{
			DefaultSettings* aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				if (res.second->mType == ResourceSubType::TYPE_DEFAULT_SETTINGS)
				{
					aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
					continue;
				}
				if (aLastSettings == nullptr)
					aSrcOutput += fmt::format("\t\tcase {0}_ID: return \"{0}\";\n", res.second->mID.c_str());
				else
					aSrcOutput += fmt::format("\t\tcase {0}_ID: return \"{0}\";\n", (aLastSettings->mIDPrefix + res.second->mID).c_str());

			}
		}
		aSrcOutput += "\t\tdefault: return \"\";\n";
		aSrcOutput += "\t}\n";
		aSrcOutput += "}\n";
		aSrcOutput += "\n";


		return aSrcOutput;
	}

	static std::string GenerateHeaderFile(const ResourceManifest& theManifest, const std::string& theFilename)
	{
		std::string aHeaderOutput;

		aHeaderOutput += "#pragma once\n";
		aHeaderOutput += "namespace Sexy\n";
		aHeaderOutput += "{\n";
		aHeaderOutput += "\tclass ResourceManager;\n";
		aHeaderOutput += "\tclass Image;\n";
		aHeaderOutput += "\tclass Font;\n";

		aHeaderOutput += fmt::format("\tImage* {}LoadImageById(ResourceManager *theManager, int theId);", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tvoid {}ReplaceImageById(ResourceManager *theManager, int theId, Image *theImage);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tbool {}ExtractResourcesByName(ResourceManager *theManager, const char *theName);\n\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tbool {}ExtractResourcesByName(ResourceManager *theManager, const char *theName);\n\n", theManifest.mFunctionPrefix.c_str());

		for (auto group : theManifest.mGroupMap)
		{
			aHeaderOutput += fmt::format("\t// {} Resources\n", group.first.c_str());
			aHeaderOutput += fmt::format("\tbool {}Extract{}Resources(ResourceManager *theMgr);\n", theManifest.mFunctionPrefix.c_str(), group.first.c_str());

			DefaultSettings* aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				std::string aTypeStr;
				switch (res.second->mType)
				{
				case ResourceSubType::TYPE_IMAGE:
					aTypeStr = "Image*";
					break;
				case ResourceSubType::TYPE_FONT:
					aTypeStr = "Font*";
					break;
				case ResourceSubType::TYPE_SOUND:
					aTypeStr = "int";
					break;
				case ResourceSubType::TYPE_DEFAULT_SETTINGS:
					aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
					continue;
				default:
					continue;
				}
				if (aLastSettings != nullptr)
					aHeaderOutput += fmt::format("\textern {} {};\n", aTypeStr.c_str(), (aLastSettings->mIDPrefix + res.second->mID).c_str());
				else
					aHeaderOutput += fmt::format("\textern {} {};\n", aTypeStr.c_str(), res.second->mID.c_str());
			}

			aHeaderOutput += "\n";

		}

		aHeaderOutput += fmt::format("\tenum {}ResourceId\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += "\t{\n";

		for (auto group : theManifest.mGroupMap)
		{
			DefaultSettings* aLastSettings = nullptr;
			for (auto res : group.second.mResourceMap)
			{
				if (res.second->mType == ResourceSubType::TYPE_DEFAULT_SETTINGS)
				{
					aLastSettings = group.second.GetDefaultSettings(res.second->mID).get();
					continue;
				}
				if (aLastSettings != nullptr)
					aHeaderOutput += fmt::format("\t\t{}_ID,\n", (aLastSettings->mIDPrefix + res.second->mID).c_str());
				else
					aHeaderOutput += fmt::format("\t\t{}_ID,\n", res.second->mID.c_str());

				//uhh todo: Aliases? whatever are they
			}

		}
		aHeaderOutput += fmt::format("\t\t{}RESOURCE_ID_MAX\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += "\t};\n\n";
		aHeaderOutput += fmt::format("\tImage* {}GetImageById(int theId);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tFont* {}GetFontById(int theId);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tint {}GetSoundById(int theId);\n\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tImage*& {}GetImageRefById(int theId);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tFont*& {}GetFontRefById(int theId);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tint& {}GetSoundRefById(int theId);\n\n", theManifest.mFunctionPrefix.c_str());

		aHeaderOutput += fmt::format("\t{}ResourceId {}GetIdByImage(Image *theImage);\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\t{}ResourceId {}GetIdByFont(Font *theFont);\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\t{}ResourceId {}GetIdBySound(int theSound);\n\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\tconst char* {}GetStringIdById(int theId);\n", theManifest.mFunctionPrefix.c_str());
		aHeaderOutput += fmt::format("\t{}ResourceId {}GetIdByStringId(const char *theStringId);\n\n", theManifest.mFunctionPrefix.c_str(), theManifest.mFunctionPrefix.c_str());

		aHeaderOutput += "} // namespace Sexy\n";


		return aHeaderOutput;
	}

private:

};
