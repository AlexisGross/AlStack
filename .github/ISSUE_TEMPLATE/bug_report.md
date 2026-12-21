name: Bug report
description: Report a reproducible defect in AlStack.
title: "Bug: "
labels: ["bug"]
assignees: []
body:
  - type: dropdown
    id: package
    attributes:
      label: NuGet package
      description: Select the package you are using, if known.
      options:
        - AlStack.UI.Xaml.Controls
        - AlStack.Text
        - AlStack.Text.Native
        - AlStack.Data.Encoding
        - AlStack.Data.Encoding.Native
        - AlStack.System
        - AlStack.System.Native
        - Other / Not sure
    validations:
      required: true
  - type: textarea
    id: summary
    attributes:
      label: Problem
      description: Describe what happened and what you expected instead.
    validations:
      required: true
  - type: textarea
    id: reproduction
    attributes:
      label: Steps to reproduce
      description: Provide the smallest sequence of steps that reproduces the issue.
      placeholder: |
        1. Configure...
        2. Run...
        3. Observe...
    validations:
      required: true
  - type: textarea
    id: example
    attributes:
      label: Minimal example or logs
      description: Include relevant XAML, C++/C# code, build output, or a screenshot. Remove secrets and personal data.
      render: text
  - type: input
    id: version
    attributes:
      label: Package version or commit
      placeholder: e.g. 1.0.0 or commit SHA
  - type: input
    id: environment
    attributes:
      label: Environment
      placeholder: Windows version, target architecture (x64/x86/ARM64/ARM), Visual Studio version, and target SDK
  - type: textarea
    id: additional-context
    attributes:
      label: Additional context