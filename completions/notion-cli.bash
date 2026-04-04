_notion_cli() {
    local cur prev cmds subcmds
    COMPREPLY=()
    cur="${COMP_WORDS[COMP_CWORD]}"
    prev="${COMP_WORDS[COMP_CWORD-1]}"
    cmds="me search page db block tree comment export import batch stats validate find inspect bulk"

    case "${prev}" in
        notion-cli)
            COMPREPLY=($(compgen -W "${cmds} --help --json --llm" -- "${cur}"))
            return 0
            ;;
        page)
            COMPREPLY=($(compgen -W "get create update append archive unarchive" -- "${cur}"))
            return 0
            ;;
        db)
            COMPREPLY=($(compgen -W "get create update query list add" -- "${cur}"))
            return 0
            ;;
        block)
            COMPREPLY=($(compgen -W "list get update delete" -- "${cur}"))
            return 0
            ;;
        comment)
            COMPREPLY=($(compgen -W "list add" -- "${cur}"))
            return 0
            ;;
        export)
            COMPREPLY=($(compgen -W "page db" -- "${cur}"))
            return 0
            ;;
        import)
            COMPREPLY=($(compgen -W "file db-file dir" -- "${cur}"))
            return 0
            ;;
        inspect)
            COMPREPLY=($(compgen -W "db page" -- "${cur}"))
            return 0
            ;;
        bulk)
            COMPREPLY=($(compgen -W "update archive" -- "${cur}"))
            return 0
            ;;
    esac
}
complete -F _notion_cli notion-cli
