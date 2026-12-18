#include "cxxopts.hpp"

#include <locale>
#include <string>
#include <vector>

// A ctype table that classifies 'x' as whitespace and takes '\n' out of both
// the space and cntrl classes. No real locale has to look like this; it is the
// smallest portable way to show that parsing never asks the global locale to
// classify a character, with no need for a particular locale to be installed.
class tweaked_ctype : public std::ctype<char>
{
  public:
  explicit tweaked_ctype(std::size_t refs = 0)
  : std::ctype<char>(table(), false, refs)
  {
  }

  private:
  static const mask*
  table()
  {
    static std::vector<mask> t(classic_table(), classic_table() + table_size);
    t[static_cast<unsigned char>('x')] =
      static_cast<mask>(t[static_cast<unsigned char>('x')] | space);
    t[static_cast<unsigned char>('\n')] =
      static_cast<mask>(t[static_cast<unsigned char>('\n')] &
                        static_cast<mask>(~static_cast<mask>(space | cntrl)));
    return t.data();
  }
};

int
main()
{
  std::locale::global(std::locale(std::locale::classic(), new tweaked_ctype));

  if (std::isspace('x', std::locale()) == false ||
      std::iscntrl('\n', std::locale()) == true)
  {
    // The facet did not take effect, so there is nothing to test here.
    return 0;
  }

  cxxopts::Options options("locale");
  try
  {
    // 'x' is whitespace to the global locale now, but it is an ordinary name
    // character and has to stay usable as both a short and a long name.
    options.add_options()("x,extra", "Extra", cxxopts::value<std::string>());
  }
  catch (const std::exception&)
  {
    return 2;
  }

  const char* accepted[] = {"test", "--extra=1", "-x", "2"};
  try
  {
    const auto result = options.parse(4, accepted);
    if (result.count("extra") != 2 || result["extra"].as<std::string>() != "2")
    {
      return 2;
    }
  }
  catch (const std::exception&)
  {
    return 2;
  }

  // '\n' is not a control character to the global locale any more, but a name
  // containing it has to stay rejected.
  const char* rejected[] = {"test", "--ex\ntra=1"};
  try
  {
    options.parse(2, rejected);
    return 2;
  }
  catch (const cxxopts::exceptions::parsing&)
  {
  }

  return 0;
}
