// A fake OpenSCAD source, for the tests of bin/builtins.py

void Builtins::init(const std::string& name, AbstractModule *module)
{
  modules.emplace(name, module);
}

void Builtins::initialize()
{
  register_builtin_fake();

  // a deprecated module
  this->deprecations.emplace("old_cube", "cube()");
  // OpenSCAD checks only the modules: reported and ignored
  this->deprecations.emplace("abs", "anything");
  this->deprecations.emplace("nowhere", "anything");
}

Builtins::Builtins()
{
  this->assignments.emplace_back(new Assignment("$fn", std::make_shared<Literal>(0.0)));
  this->assignments.emplace_back(
    new Assignment("$preview", std::make_shared<Literal>()));  // undef
  auto aVector = std::make_shared<Vector>(Location::NONE);
  aVector->emplace_back(new Literal(0.0));
  aVector->emplace_back(new Literal(1.5));
  this->assignments.emplace_back(new Assignment("$vpt", aVector));
}
