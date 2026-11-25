#!/bin/sh

svn info .. | awk 'BEGIN{FS=": "} $1=="Last Changed Rev" || $1=="最后修改的版本" {print $2}'