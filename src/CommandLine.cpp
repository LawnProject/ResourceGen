#include "CommandLine.h"
#include "GUI/ResourceManifest.h"
#include "GUI/ResourceSourceGen.h"
#include <string_view>
#include <vector>

static constexpr const char* USAGE =
	"Usage:\n"
	"  ResourceGen                                             open the window\n"
	"  ResourceGen generate <manifest> <output> [options]      write <output>.cpp and <output>.h\n"
	"\n"
	"Options:\n"
	"  --prefix <name>      prefix of the generated functions and types\n"
	"  --header <path>      how the source includes its header (default \"Resources.h\")\n"
	"  --manager <path>     how the source includes the resource manager\n"
	"                       (default \"SexyAppFramework/ResourceManager.h\")\n"
	"  -h, --help           show this help\n";

static int UsageError(const std::string& theMessage)
{
	fmt::print(stderr, "{}\n\n{}", theMessage, USAGE);
	return 2;
}

int RunCommandLine(int argc, char** argv)
{
	ResourceManifest aManifest;
	std::vector<std::string> aPaths;

	for (int i = 1; i < argc; i++)
	{
		const std::string_view anArg = argv[i];
		if (anArg == "-h" || anArg == "--help")
		{
			fmt::print("{}", USAGE);
			return 0;
		}
		if (anArg == "--prefix" || anArg == "--header" || anArg == "--manager")
		{
			if (++i == argc)
				return UsageError(fmt::format("The value of {} is missing.", anArg));
			if (anArg == "--prefix")
				aManifest.mFunctionPrefix = argv[i];
			else if (anArg == "--header")
				aManifest.mHeaderPath = fmt::format("\"{}\"", argv[i]);
			else
				aManifest.mManagerPath = fmt::format("\"{}\"", argv[i]);
		}
		else if (!anArg.empty() && anArg[0] == '-')
			return UsageError(fmt::format("Unknown option {}.", anArg));
		else
			aPaths.emplace_back(anArg);
	}

	if (aPaths.size() != 3)
		return UsageError("Expected a command, a manifest and an output path.");
	if (aPaths[0] != "generate")
		return UsageError(fmt::format("Unknown command {}.", aPaths[0]));

	if (!aManifest.Import(aPaths[1]))
	{
		fmt::print(stderr, "{}: {}\n", aPaths[1], aManifest.mError);
		return 1;
	}
	if (!ResourceSourceGen::WriteFiles(aManifest, aPaths[2]))
	{
		fmt::print(stderr, "Can't write {}.cpp and .h\n", aPaths[2]);
		return 1;
	}
	return 0;
}
