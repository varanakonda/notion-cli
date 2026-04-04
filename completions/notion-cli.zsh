#compdef notion-cli

_notion-cli() {
    local -a commands
    commands=(
        'me:Show bot info'
        'search:Search workspace'
        'page:Page operations'
        'db:Database operations'
        'block:Block operations'
        'tree:Print page tree'
        'comment:Comment operations'
        'export:Export to Markdown/Obsidian'
        'import:Import from Markdown/Obsidian'
        'batch:Execute batch operations'
        'stats:Database statistics'
        'validate:Validate database integrity'
        'find:Smart query with filters'
        'inspect:Inspect workspace structure'
        'bulk:Mass operations'
    )

    _arguments -C \
        '--json[Raw JSON output]' \
        '--llm[Compact output for AI agents]' \
        '--help[Show help]' \
        '1: :->command' \
        '*:: :->args'

    case $state in
        command)
            _describe -t commands 'notion-cli command' commands
            ;;
        args)
            case $words[1] in
                page)   _values 'subcommand' get create update append archive unarchive ;;
                db)     _values 'subcommand' get create update query list add ;;
                block)  _values 'subcommand' list get update delete ;;
                comment) _values 'subcommand' list add ;;
                export) _values 'subcommand' page db ;;
                import) _values 'subcommand' file db-file dir ;;
                inspect) _values 'subcommand' db page ;;
                bulk)   _values 'subcommand' update archive ;;
            esac
            ;;
    esac
}

_notion-cli
