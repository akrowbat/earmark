function __earmark_complete
    set -l cmd (commandline -opc)
    set -l opts --artist --genre --album --track --title --year --autonumber --extract-cover --strip-cover --add-cover --export-json --import-json --strip --print --interactive --dry-run --force --verbose --log --config --create-config --version --help
    for o in $opts
        printf "%s\n" $o
    end
end
complete -c earmark -f -a '(__earmark_complete)'
