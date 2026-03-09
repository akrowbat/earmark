# Bash completion for earmark
_earmark()
{
    local cur prev opts
    COMPREPLY=()
    cur="${COMP_WORDS[COMP_CWORD]}"
    opts="--artist --genre --album --track --title --year --autonumber --extract-cover --strip-cover --add-cover --export-json --import-json --strip --print --interactive --dry-run --force --verbose --log --config --create-config --version --help"
    if [[ ${cur} == -* ]] ; then
        COMPREPLY=( $(compgen -W "${opts}" -- ${cur}) )
        return 0
    fi
}
complete -F _earmark earmark
