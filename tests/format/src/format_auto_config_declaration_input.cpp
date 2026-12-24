[[nodiscard]] customAnnotation ns::Result Build(
    const Input& input,
    const Options& options
) {
    const auto& value = input.value;
    return {.value = value};
}
