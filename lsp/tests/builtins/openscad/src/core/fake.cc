// A fake OpenSCAD source, for the tests of bin/builtins.py

void register_builtin_fake()
{
  Builtins::init("cube", new BuiltinModule(builtin_cube),
                 {
                   "cube(size)",
                   "cube(size, center = true)",  // a comment
                 });
  Builtins::init("old_cube", new BuiltinModule(builtin_old_cube), {"old_cube(size, center = false)"});
  Builtins::init("roof", new BuiltinModule(builtin_roof, &Feature::ExperimentalRoof), {"roof(method = \"voronoi\")"});
  Builtins::init(
    "text", new BuiltinModule(builtin_text),
    {
      R"(text(text = "", size = 10 [, $fn]))",
      "text(text, "
      "halign = \"left\")",
    });
  Builtins::init("union", new BuiltinModule(builtin_union));
  Builtins::init("for", new BuiltinModule(builtin_for), {"for(i = [0:1])"});
  Builtins::init("abs", new BuiltinFunction(&builtin_abs), {"abs(number) -> number"});
}

void ScopeContext::init()
{
  set_variable("PI", M_PI);
  set_variable("$children", Value(double(this->children.size())));
  auto fe = parameters["$fe"].toDouble();
}

// implementations: the parameters come from Parameters::parse()

static std::shared_ptr<AbstractNode> builtin_cube(const ModuleInstantiation *inst, Arguments arguments)
{
  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(), {"size", "center"});
  return node;
}

// reached through another function receiving the arguments
static std::shared_ptr<AbstractNode> do_old_cube(const ModuleInstantiation *inst, Arguments arguments, bool flag)
{
  Parameters parameters = Parameters::parse(std::move(arguments), inst->location(),
                                            {"size"}, {"center", "$fn"});
  return node;
}

static std::shared_ptr<AbstractNode> builtin_old_cube(const ModuleInstantiation *inst, Arguments arguments)
{
  return do_old_cube(inst, std::move(arguments), true);
}

static std::shared_ptr<AbstractNode> builtin_text(const ModuleInstantiation *inst, Arguments arguments)
{
  // not '{' in a string, not ')' in a comment
  auto parameters = Parameters::parse(std::move(arguments), inst->location(), {"text", "size"},
                                      {"halign"});
  return node;
}

// by position only: no parameters
Value builtin_abs(Arguments arguments, const Location& loc)
{
  return Value(std::fabs(arguments[0]->toDouble()));
}
